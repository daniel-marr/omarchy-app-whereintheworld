// Where in the World: learn the world's countries, capitals, flags,
// currencies, oceans and seas on a map or a globe.

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QSurfaceFormat>
#include <QUrl>
#include <QtQml>

#include "app.h"
#include "geodata.h"
#include "install.h"
#include "localplayers.h"
#include "mapitem.h"
#include "settings.h"
#include "sound.h"
#include "store.h"
#include "omarchyui.h"
#include "translator.h"

namespace {
const QStringList kRegions = {"world", "africa", "asia", "europe", "north-america", "south-america", "oceania", "water"};
const QStringList kPrompts = {"country", "capital", "flag", "currency-find", "currency-pick", "water"};
}

int main(int argc, char *argv[]) {
    // --install, --uninstall and --version need no window or display: answer
    // them before a GUI application exists.
    for (int i = 1; i < argc; ++i) {
        const QByteArray arg = argv[i];
        if (arg == "--version" || arg == "-v") {
            printf("whereintheworld %s\n", APP_VERSION);
            return 0;
        }
        if (arg == "--install" || arg == "--uninstall") {
            QCoreApplication core(argc, argv);
            core.setApplicationVersion(QStringLiteral(APP_VERSION));
            return arg == "--install" ? Install::install() : Install::uninstall();
        }
    }

    // Multisampling smooths the edges of the map's triangles.
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication application(argc, argv);
    application.setApplicationName("whereintheworld");
    application.setApplicationVersion(QStringLiteral(APP_VERSION));
    // Matches the window to whereintheworld.desktop, so the compositor
    // (Wayland app_id) and the launcher pick up the installed icon.
    application.setDesktopFileName("whereintheworld");
    application.setWindowIcon(QIcon::fromTheme("whereintheworld"));

    QCommandLineParser parser;
    parser.setApplicationDescription("Learn the world's countries, capitals, flags, currencies, oceans and seas.");
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption region("region", "Open straight into a quiz of this region: " + kRegions.join(", ") + ".", "region");
    QCommandLineOption prompt("prompt", "What the quiz asks for: " + kPrompts.join(", ") + ".", "prompt", "country");
    QCommandLineOption hard("hard", "No hints and no reveal.");
    QCommandLineOption globe("globe", "Play on the globe.");
    QCommandLineOption install("install", "Install to ~/.local/bin and add to the app launcher, with the icon.");
    QCommandLineOption uninstall("uninstall", "Remove what --install added. Players, scores and settings are kept.");
    parser.addOptions({region, prompt, hard, globe, install, uninstall});
    parser.process(application);

    QVariantMap startup;
    if (parser.isSet(region)) {
        if (!kRegions.contains(parser.value(region)) || !kPrompts.contains(parser.value(prompt))) {
            fprintf(stderr, "whereintheworld: unknown region or prompt; see --help\n");
            return 1;
        }
        startup = {{"region", parser.value(region)}, {"prompt", parser.value(prompt)}, {"hard", parser.isSet(hard)}};
        if (parser.isSet(globe))
            startup.insert("view", "globe");
    }

    // The kit draws every part of its controls itself; the Basic style keeps
    // a platform style from adding its own underneath.
    QQuickStyle::setStyle("Basic");
    OmarchyUi::registerTypes();

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    application.installTranslator(&translator);

    QStringList problems;
    GeoData geo;
    QString error;
    if (!geo.load(":/data/places.json", ":/data/world.bin", &error))
        problems << QCoreApplication::translate("main", "The map data didn't load: %1").arg(error);
    geo.setLanguage(translator.language());

    Settings settings;
    Store store;
    const QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/whereintheworld.db";
    if (!store.open(dbPath, &error))
        problems << QCoreApplication::translate("main", "Scores can't be saved: %1").arg(error);

    // The only place local players are created. When OmaEdu arrives, its
    // provider is constructed here instead (see players.h).
    LocalPlayers players(&store, settings.player());
    QObject::connect(&players, &LocalPlayers::currentChanged, &settings, &Settings::setPlayer);

    Sound sound(&settings);
    App app(&geo, &store, &players, &players, &sound, &settings);
    app.setStartup(startup);
    app.setProblem(problems.join('\n'));

    MapItem::setGeoData(&geo);
    qmlRegisterType<MapItem>("WhereInTheWorld", 1, 0, "WorldMap");
    qmlRegisterSingletonType(QUrl("qrc:/qml/MapPalette.qml"), "WhereInTheWorld", 1, 0, "MapPalette");

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, [&] {
        app.setLanguage(translator.language());
        engine.retranslate();
    });
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("app", &app);
    engine.rootContext()->setContextProperty("players", &players);
    engine.rootContext()->setContextProperty("settings", &settings);
    engine.rootContext()->setContextProperty("sound", &sound);
    engine.load(QUrl("qrc:/qml/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return application.exec();
}
