#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QImage>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "geodata.h"
#include "hints.h"
#include "localplayers.h"
#include "projection.h"
#include "quizsession.h"
#include "settings.h"
#include "store.h"
#include "theme.h"
#include "translator.h"

namespace {

void write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

// The place a quiz is asking about, by matching its prompt to a name.
QString answerFor(const GeoData &geo, QuizSession &quiz) {
    const QString prompt = quiz.promptText();
    for (int i = 1; i < geo.count(); ++i) {
        const Place &p = geo.place(i);
        if (quiz.prompt() == "capital" ? p.capitals.value(0) == prompt && p.quiz : geo.name(i) == prompt)
            if (quiz.scopeIds().contains(p.id))
                return p.id;
    }
    return {};
}

QString wrongFor(const GeoData &geo, QuizSession &quiz, const QString &right) {
    for (const auto &id : quiz.scopeIds())
        if (id != right && !geo.place(geo.indexOf(id)).currencies.isEmpty())
            return id;
    return {};
}

} // namespace

// The source folder, found next to this file wherever the build runs.
#define SRC_DIR QFileInfo(QFINDTESTDATA("../src/main.cpp")).absolutePath()

class WhereInTheWorldTests : public QObject {
    Q_OBJECT

    GeoData geo;

private slots:
    void initTestCase() {
        QString error;
        QVERIFY2(geo.load(":/data/places.json", ":/data/world.bin", &error), qPrintable(error));
    }

    // --- Data ---------------------------------------------------------------

    void dataHasTheCountries() {
        int quiz = 0;
        for (const auto &p : geo.places())
            if (p.kind == Place::Country && p.quiz)
                ++quiz;
        QCOMPARE(quiz, 198);   // 197 states plus French Guiana
        QVERIFY(geo.place(geo.indexOf("GUF")).quiz);
        QCOMPARE(geo.regionPlaces("water").size(), 27);
        QVERIFY(geo.place(geo.indexOf("RUS")).inRegion("europe"));
        QVERIFY(geo.place(geo.indexOf("RUS")).inRegion("asia"));
        QVERIFY(geo.place(geo.indexOf("UNK")).quiz);
        QVERIFY(geo.place(geo.indexOf("TWN")).quiz);
        QVERIFY(!geo.place(geo.indexOf("GGY")).quiz);   // Guernsey: a territory
    }

    void everyQuizPlaceIsDrawnAndNamed() {
        QVector<bool> drawn(geo.count(), false);
        for (quint16 p : geo.meshPlace)
            drawn[p] = true;
        for (int i = 1; i < geo.count(); ++i) {
            const Place &p = geo.place(i);
            if (!p.quiz)
                continue;
            QVERIFY2(drawn[i], qPrintable(p.name));
            QVERIFY2(!p.name.isEmpty() && !p.bbox.isNull(), qPrintable(p.id));
            QVERIFY2(p.kind != Place::Country || !p.capitals.isEmpty(), qPrintable(p.name));
        }
    }

    void hitTestingFindsPlaces_data() {
        QTest::addColumn<double>("lon");
        QTest::addColumn<double>("lat");
        QTest::addColumn<bool>("water");
        QTest::addColumn<QString>("id");
        QTest::newRow("Paris") << 2.35 << 48.85 << false << "FRA";
        QTest::newRow("Rome") << 12.50 << 41.88 << false << "ITA";
        QTest::newRow("Maseru, inside South Africa") << 27.48 << -29.31 << false << "LSO";
        QTest::newRow("Chukotka, past 180°") << 178.0 << 66.0 << false << "RUS";
        QTest::newRow("Kosovo") << 21.0 << 42.6 << false << "UNK";
        QTest::newRow("French Guiana, not France") << -53.0 << 4.0 << false << "GUF";
        QTest::newRow("Réunion, not France") << 55.54 << -21.12 << false << "REU";
        QTest::newRow("Svalbard, not Norway") << 17.0 << 78.5 << false << "SJM";
        QTest::newRow("Bonaire, not the Netherlands") << -68.25 << 12.16 << false << "BES";
        QTest::newRow("Mid-Atlantic") << -40.0 << 30.0 << true << "water:atlantic-ocean";
        QTest::newRow("Mid-Pacific, west of 180°") << 175.0 << 10.0 << true << "water:pacific-ocean";
        QTest::newRow("Ocean on the land layer") << -40.0 << 30.0 << false << "";
    }
    void hitTestingFindsPlaces() {
        QFETCH(double, lon);
        QFETCH(double, lat);
        QFETCH(bool, water);
        QFETCH(QString, id);
        const int i = geo.hit(lon, lat, water);
        QCOMPARE(i > 0 ? geo.place(i).id : QString(), id);
    }

    void namesFollowTheLanguage() {
        GeoData translated;
        QVERIFY(translated.load());
        translated.setLanguage("de");
        QCOMPARE(translated.name("DEU"), QString("Deutschland"));
        translated.setLanguage("pt-BR");   // falls back to pt
        QCOMPARE(translated.name("DEU"), QString("Alemanha"));
        translated.setLanguage("en");
        QCOMPARE(translated.name("DEU"), QString("Germany"));
    }

    // --- Projections ----------------------------------------------------------

    void projectionsRoundTrip_data() {
        QTest::addColumn<int>("kind");
        QTest::addColumn<double>("lambda");
        QTest::addColumn<double>("phi");
        QTest::newRow("Equal Earth") << int(Projection::EqualEarth) << 0.0 << 0.0;
        QTest::newRow("Mercator") << int(Projection::Mercator) << 0.0 << 0.0;
        QTest::newRow("Miller, turned") << int(Projection::Miller) << 46.0 << 0.0;
        QTest::newRow("Mercator, Pacific") << int(Projection::Mercator) << -170.0 << 0.0;
        QTest::newRow("Globe") << int(Projection::Orthographic) << -20.0 << -40.0;
    }
    void projectionsRoundTrip() {
        QFETCH(int, kind);
        QFETCH(double, lambda);
        QFETCH(double, phi);
        Projection p;
        p.kind = Projection::Kind(kind);
        p.lambda = lambda;
        p.phi = phi;
        p.k = 300;
        p.tx = 640;
        p.ty = 400;
        for (const QPointF ll : {QPointF(20, 40), QPointF(10, 60), QPointF(35, 25), QPointF(-5, 45)}) {
            QPointF s;
            QVERIFY(p.forward(ll.x(), ll.y(), &s));
            double lon = 0, lat = 0;
            QVERIFY(p.inverse(s, &lon, &lat));
            QVERIFY2(qAbs(lon - ll.x()) < 1e-6 && qAbs(lat - ll.y()) < 1e-6,
                     qPrintable(QString("%1,%2 -> %3,%4").arg(ll.x()).arg(ll.y()).arg(lon).arg(lat)));
        }
    }

    void theGlobeHidesItsFarSide() {
        Projection p;
        p.kind = Projection::Orthographic;
        p.lambda = 0;
        p.k = 100;
        QPointF s;
        QVERIFY(p.forward(10, 10, &s));
        QVERIFY(!p.forward(180, 0, &s));
        double lon = 0, lat = 0;
        QVERIFY(!p.inverse(QPointF(150, 0), &lon, &lat));   // off the disc
    }

    void fittingFillsTheRectangle() {
        Projection p;
        p.kind = Projection::Mercator;
        const QRectF rect(0, 0, 800, 600);
        p.fit(rect, Projection::boxOutline(-25, 34, 45, 71));
        QPointF a, b;
        p.forward(-25, 71, &a);
        p.forward(45, 34, &b);
        QVERIFY(qAbs(a.x() - 0) < 1 || qAbs(a.y() - 0) < 1);
        QVERIFY(rect.adjusted(-1, -1, 1, 1).contains(a) && rect.adjusted(-1, -1, 1, 1).contains(b));
    }

    // --- Quiz rules -------------------------------------------------------------

    void aWrongAnswerIsARetryNotASkip() {
        QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "europe"}}), nullptr, 7);
        quiz.setAdvanceDelay(0);
        const QString right = answerFor(geo, quiz);
        QVERIFY(!right.isEmpty());
        quiz.submit(wrongFor(geo, quiz, right));
        QCOMPARE(quiz.index(), 0);
        QCOMPARE(quiz.feedback(), QString("wrong"));
        quiz.submit(right);
        QTRY_COMPARE(quiz.index(), 1);
        QCOMPARE(quiz.firstTry(), 0);   // right, but not first time
        QCOMPARE(quiz.results().first().wrongAttempts, 1);
    }

    void softRevealsAfterTwoMissesHardNever() {
        for (const bool hard : {false, true}) {
            QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "africa"}, {"hard", hard}}), nullptr, 3);
            const QString right = answerFor(geo, quiz);
            const QString wrong = wrongFor(geo, quiz, right);
            quiz.submit(wrong);
            QVERIFY(quiz.revealId().isEmpty());
            quiz.submit(wrong);
            QCOMPARE(quiz.revealId(), hard ? QString() : right);
            quiz.showHint();
            QCOMPARE(quiz.hintShown(), !hard);
        }
    }

    void hintsNeverNameTheAnswer() {
        for (int i = 1; i < geo.count(); ++i) {
            const Place &p = geo.place(i);
            if (p.kind != Place::Country || !p.quiz)
                continue;
            // Neighbours may share part of the name (Guinea-Bissau); take
            // them out, then the place's own name must not be left.
            QString hint = Hints::forPlace(geo, i, "country");
            for (const auto &b : p.borders)
                hint.remove(geo.name(b));
            QVERIFY2(!hint.contains(p.name), qPrintable(p.name + ": " + hint));
        }
    }

    void stickyKeepsFoundPlacesMarked() {
        for (const bool sticky : {true, false}) {
            QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "south-america"}, {"sticky", sticky}}), nullptr, 5);
            quiz.setAdvanceDelay(0);
            for (int n = 0; n < 3; ++n) {
                quiz.submit(answerFor(geo, quiz));
                QTRY_COMPARE(quiz.index(), n + 1);
            }
            QCOMPARE(quiz.foundIds().size(), sticky ? 3 : 0);
        }
    }

    void aFullRunScoresFirstTries() {
        QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "oceania"}, {"prompt", "capital"}, {"hard", true}}), nullptr, 11);
        quiz.setAdvanceDelay(0);
        QSignalSpy events(&quiz, &QuizSession::learningEvent);
        int n = 0;
        while (!quiz.finished()) {
            if (n++ == 0)
                quiz.submit(wrongFor(geo, quiz, answerFor(geo, quiz)));
            quiz.submit(answerFor(geo, quiz));
            QTRY_VERIFY(quiz.finished() || quiz.feedback().isEmpty());
        }
        QCOMPARE(quiz.total(), 14);
        QCOMPARE(quiz.firstTry(), 13);
        QStringList types;
        for (const auto &e : events)
            types << e.first().toMap().value("type").toString();
        QCOMPARE(types.first(), QString("started"));
        QVERIFY(types.contains("completed"));
        QVERIFY(types.contains("mastered"));   // 13 of 14 on Hard is over 90%
        QCOMPARE(events.first().first().toMap().value("skill").toString(), QString("geo.locate.capital.oceania"));
    }

    void aSharedCurrencyIsAskedOnceAndAnyUserIsRight() {
        QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "europe"}, {"prompt", "currency-find"}}), nullptr, 2);
        quiz.setAdvanceDelay(0);
        int euros = 0;
        while (!quiz.finished()) {
            if (quiz.promptText() == "euro" || quiz.promptText() == "Euro") {
                ++euros;
                quiz.submit("PRT");   // any eurozone country will do
                QCOMPARE(quiz.feedback(), QString("right"));
                QVERIFY(quiz.foundIds().contains("DEU"));   // and the whole eurozone lights up
            } else {
                // Answer through a country that uses it.
                QString id;
                for (const auto &scope : quiz.scopeIds())
                    for (const auto &c : geo.place(geo.indexOf(scope)).currencies)
                        if (c.name == quiz.promptText())
                            id = scope;
                quiz.submit(id);
            }
            QTRY_VERIFY(quiz.finished() || quiz.feedback().isEmpty());
        }
        QCOMPARE(euros, 1);
    }

    void nameTheCurrencyOffersFourIncludingTheAnswer() {
        QuizSession quiz(&geo, QuizConfig::fromMap({{"region", "asia"}, {"prompt", "currency-pick"}}), nullptr, 9);
        const QStringList choices = quiz.choices();
        QCOMPARE(choices.size(), 4);
        QCOMPARE(QSet<QString>(choices.begin(), choices.end()).size(), 4);
        const Place &p = geo.place(geo.indexOf(quiz.targetId()));
        QVERIFY(quiz.choices().contains(p.currencies.first().name));
        quiz.submit(p.id);   // the map doesn't answer this one
        QCOMPARE(quiz.feedback(), QString());
        const int wrong = quiz.choices().indexOf(p.currencies.first().name) == 0 ? 1 : 0;
        quiz.choose(wrong);
        quiz.choose(wrong);
        QCOMPARE(quiz.revealChoice(), quiz.choices().indexOf(p.currencies.first().name));
    }

    void practiceAsksOnlyTheMissedOnes() {
        QuizConfig config = QuizConfig::fromMap({{"region", "europe"}, {"only", QStringList{"FRA", "DEU", "LUX"}}});
        QuizSession quiz(&geo, config, nullptr, 1);
        QCOMPARE(quiz.total(), 3);
        QVERIFY(quiz.practice());
        QVERIFY(quiz.scopeIds().size() > 40);   // the whole region still draws normally
    }

    void waterQuizzes() {
        QuizSession quiz(&geo, QuizConfig::fromMap({{"prompt", "water"}}), nullptr, 4);
        QCOMPARE(quiz.region(), QString("water"));
        QCOMPARE(quiz.total(), 27);
        quiz.showHint();
        QVERIFY(!quiz.hint().isEmpty());
    }

    // --- Storage and players ------------------------------------------------------

    void runsRoundTrip() {
        QTemporaryDir dir;
        Store store("t1");
        QVERIFY(store.open(dir.filePath("t.db")));
        RunRecord run;
        run.player = "p1";
        run.startedAt = QDateTime::currentDateTimeUtc();
        run.region = "europe";
        run.prompt = "country";
        run.score = 40;
        run.total = 46;
        run.items = {{"FRA", 0, false, false, 1200}, {"LUX", 3, true, true, 9000}};
        const qint64 first = store.addRun(run);
        QVERIFY(first > 0);
        run.score = 44;
        const qint64 second = store.addRun(run);
        QCOMPARE(store.bestPercent("p1", "europe", "country", false, second), 87);
        const auto runs = store.runs("p1", "europe", "country", 10, true);
        QCOMPARE(runs.size(), 2);
        QCOMPARE(runs.first().items.size(), 2);
        QCOMPARE(runs.first().items.at(1).wrongAttempts, 3);
        store.deleteRunsFor("p1");
        QVERIFY(store.runs("p1").isEmpty());
    }

    void localPlayers() {
        QTemporaryDir dir;
        Store store("t2");
        QVERIFY(store.open(dir.filePath("t.db")));
        LocalPlayers players(&store, QString());
        QVERIFY(players.list().isEmpty());
        const QString maya = players.add("  Maya ");
        QCOMPARE(players.currentName(), QString("Maya"));
        const QString leo = players.add("Leo");
        QCOMPARE(players.currentId(), leo);
        QVERIFY(players.rename(maya, "Maya R"));
        RunRecord run;
        run.player = leo;
        run.startedAt = QDateTime::currentDateTimeUtc();
        run.total = 1;
        players.runFinished(run);
        players.event({{"type", "attempted"}, {"at", "2026-12-06T00:00:00Z"}});
        QCOMPARE(store.eventCount(leo), 1);
        players.remove(leo);
        QCOMPARE(players.list().size(), 1);
        QCOMPARE(players.currentName(), QString("Maya R"));
        QVERIFY(store.runs(leo).isEmpty());
        QCOMPARE(store.eventCount(leo), 0);
    }

    // Local accounts must stay deletable when OmaEdu arrives: only main.cpp
    // and the local players' own files may know about them.
    void onlyMainKnowsAboutLocalPlayers() {
        QDirIterator it(SRC_DIR, {"*.cpp", "*.h"}, QDir::Files);
        while (it.hasNext()) {
            const QString path = it.next();
            const QString name = QFileInfo(path).fileName();
            if (name.startsWith("localplayers.") || name == "main.cpp")
                continue;
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QVERIFY2(!file.readAll().contains("#include \"localplayers.h\""), qPrintable(name));
        }
    }

    void mapStyleSetting() {
        QTemporaryDir dir;
        Settings settings(dir.filePath("config.ini"));
        // Defaults match a fresh install: Map style, Soft help, open in Map, all toggles on.
        QCOMPARE(settings.mapStyle(), QString("map"));
        QVERIFY(!settings.hard());
        QCOMPARE(settings.view(), QString("map"));
        QVERIFY(settings.sticky());
        QVERIFY(settings.labels());
        QVERIFY(settings.sound());
        settings.setMapStyle("theme");
        QCOMPARE(settings.mapStyle(), QString("theme"));
        settings.setMapStyle("satellite");
        QCOMPARE(Settings(dir.filePath("config.ini")).mapStyle(), QString("satellite"));
        settings.setMapStyle("sepia");   // unknown styles fall back to Map
        QCOMPARE(settings.mapStyle(), QString("map"));
        QVERIFY(!QImage(":/imagery/earth.jpg").isNull());
    }

    // --- Theme ----------------------------------------------------------------------

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path(), nullptr, QString(), QString());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor(Qt::black));
        QVERIFY(theme.dark());
        QCOMPARE(theme.mapPalette().size(), 6);
        QCOMPARE(theme.fontBody(), 14);
        QCOMPARE(theme.radius(), 0);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"light\"\naccent = \"#1e66f5\"\nbackground = \"#eff1f5\"\nforeground = \"#4c4f69\"\n"
              "blue = \"#1e66f5\"\ngreen = \"#40a02b\"\nyellow = \"#df8e1d\"\nmagenta = \"#8839ef\"\ncyan = \"#179299\"\nred = \"#d20f39\"\n");
        Theme theme(dir.path(), nullptr, QString(), QString());
        QVERIFY(!theme.dark());
        QCOMPARE(theme.accent(), QColor("#1e66f5"));
        QCOMPARE(theme.right(), QColor("#40a02b"));
        QCOMPARE(theme.wrong(), QColor("#d20f39"));
        QVERIFY(!theme.monochrome());
        QVERIFY(Theme::contrast(theme.muted(), theme.panel()) >= 4.5);
        // No map fill may pass for right or wrong.
        for (const auto &v : theme.mapPalette()) {
            const QColor c = v.value<QColor>();
            const int h = c.hslHue();
            QVERIFY2(!(h >= 80 && h <= 160 && c.hslSaturationF() > .3), qPrintable(c.name()));
        }
    }

    void aMonochromeThemeStillShowsGreenAndRed() {
        // Solitude defines green and red as greys.
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "accent = \"#798186\"\nbackground = \"#101315\"\nforeground = \"#cacccc\"\nred = \"#565d60\"\n"
              "yellow = \"#d9dbdc\"\ngreen = \"#9fa5a9\"\ncyan = \"#707070\"\nblue = \"#798186\"\nmagenta = \"#aeaeae\"\n");
        Theme theme(dir.path(), nullptr, QString(), QString());
        QVERIFY(theme.monochrome());
        QVERIFY(theme.right().hslHue() >= 90 && theme.right().hslHue() <= 150);
        QVERIFY(theme.wrong().hslHue() <= 15 || theme.wrong().hslHue() >= 345);
    }

    void themeReadsTheTypeScaleAndFollowsChanges() {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/shell.toml", "[font]\nbase-size = 15\n# body = 99\nheading = 30\n[controls]\nnormal-border-width = 2\n");
        Theme theme(dir.path(), nullptr, QString(), QString());
        QCOMPARE(theme.fontBody(), 18);        // 15 * 7/6
        QCOMPARE(theme.fontHeading(), 35);     // the override, 30 * 7/6
        QCOMPARE(theme.controlBorderWidth(), 2);
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        QTRY_COMPARE(theme.accent(), QColor("#112233"));
    }

    void themeFollowsHyprlandRoundingAndTheFont() {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), hyprctl = dir.filePath("hyprctl"), fc = dir.filePath("fc-match");
        write(hyprctl, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        write(fc, "#!/bin/sh\nprintf 'Some Mono,Some Mono NF'\n");
        for (const auto &f : {hyprctl, fc})
            QVERIFY(QFile::setPermissions(f, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");
        Theme theme(dir.path(), nullptr, hyprctl, fc);
        QTRY_COMPARE(theme.fontFamily(), QString("Some Mono"));
        write(response, "{\"int\":9}");
        QTRY_COMPARE(theme.radius(), 9);
        QCOMPARE(theme.radiusSmall(), 4);
    }

    void tomlParsing() {
        QTemporaryDir dir;
        write(dir.filePath("a.toml"), "top = \"x\"\n# comment = 1\n[font]\nbase-size = 13 # trailing\nname = 'single'\n");
        const auto t = Theme::readToml(dir.filePath("a.toml"));
        QCOMPARE(t.value("").value("top"), QString("x"));
        QCOMPARE(t.value("font").value("base-size"), QString("13"));
        QCOMPARE(t.value("font").value("name"), QString("single"));
        QVERIFY(!t.value("").contains("comment"));
    }

    // --- Translator (from the Omarchy template) ----------------------------------

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
    }

    void englishPluralsAreComplete() {
        // Every counted string in the code needs its forms in en.json, or
        // English shows "1 countries".
        QFile en(SRC_DIR + "/i18n/en.json");
        QVERIFY(en.open(QIODevice::ReadOnly));
        const QJsonObject catalog = QJsonDocument::fromJson(en.readAll()).object();
        const QRegularExpression counted(R"re((?:qsTr|tr)\(\s*"([^"]*%n[^"]*)")re");
        QDirIterator it(SRC_DIR, {"*.cpp", "*.qml"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QFile file(it.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            auto matches = counted.globalMatch(QString::fromUtf8(file.readAll()));
            while (matches.hasNext()) {
                const QString key = matches.next().captured(1);
                QVERIFY2(catalog.value(key).isObject(), qPrintable(QFileInfo(file).fileName() + ": " + key));
            }
        }
    }
};

QTEST_MAIN(WhereInTheWorldTests)
#include "whereintheworld_tests.moc"
