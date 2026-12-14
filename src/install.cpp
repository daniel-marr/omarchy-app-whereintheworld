#include "install.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>

// What goes where, for the user running it (no root):
//
//   ~/.local/bin/whereintheworld                          the binary
//   ~/.local/share/applications/whereintheworld.desktop   the launcher entry
//
// and the icon. Under Omarchy it follows the theme as Omarchy's own apps do:
// the templates go in the user's icon sets, ~/.config/omarchy/icons/<set>/,
// and omarchy-theme-set-icons draws them and links the drawn icon where
// launchers look, redrawing it on every theme switch. The fixed icon goes at
// the top of ~/.local/share/icons, which launchers only fall back to when no
// theme has the icon, so the drawn one wins. Anywhere else the fixed icon goes
// in hicolor, where every launcher finds it.
//
// Notes, scores and settings are never touched by either command.

namespace {

const QString kName = QStringLiteral("whereintheworld");

QTextStream &out() {
    static QTextStream stream(stdout);
    return stream;
}

QString home() { return QDir::homePath(); }

QString dataHome() {
    const QString xdg = qEnvironmentVariable("XDG_DATA_HOME");
    return xdg.isEmpty() ? home() + "/.local/share" : xdg;
}

QString binPath() { return home() + "/.local/bin/" + kName; }
QString desktopPath() { return dataHome() + "/applications/" + kName + ".desktop"; }
QString hicolorPath() { return dataHome() + "/icons/hicolor/scalable/apps/" + kName + ".svg"; }
QString fallbackPath() { return dataHome() + "/icons/" + kName + ".svg"; }
// omarchy-theme-set-icons reads ~/.config/omarchy/icons whatever XDG_CONFIG_HOME says.
QString templatePath(const QString &set) { return home() + "/.config/omarchy/icons/" + set + "/" + kName + ".svg.tpl"; }
const QStringList kSets = {QStringLiteral("papercraft"), QStringLiteral("arcade")};

QString omarchyIcons() { return QStandardPaths::findExecutable(QStringLiteral("omarchy-theme-set-icons")); }

bool write(const QString &path, const QByteArray &bytes, QFileDevice::Permissions perms = {}) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        out() << "  could not write " << path << "\n";
        return false;
    }
    if (perms)
        QFile::setPermissions(path, perms);
    out() << "  " << path << "\n";
    return true;
}

QByteArray resource(const QString &name) {
    QFile file(":/install/" + name);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void remove(const QString &path) {
    const QFileInfo info(path);
    if (info.exists() || info.isSymLink()) {
        QFile::remove(path);
        out() << "  removed " << path << "\n";
    }
}

// Omarchy links the drawn icon here. A real file in its place counts as the
// user's own icon and is never replaced, so an install clears one (an older
// install's fixed icon); an uninstall only takes away the fixed icon it put
// there itself.
void clearHicolor(bool onlyOurs) {
    const QFileInfo info(hicolorPath());
    if (!info.exists() || info.isSymLink())
        return;
    QFile file(hicolorPath());
    if (!onlyOurs || (file.open(QIODevice::ReadOnly) && file.readAll() == resource(kName + ".svg")))
        remove(hicolorPath());
}

bool runOmarchyIcons() {
    const QString tool = omarchyIcons();
    if (tool.isEmpty())
        return false;
    QProcess process;
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.start(tool, {});
    return process.waitForFinished(60000) && process.exitCode() == 0;
}

void refreshLauncher() {
    const QString tool = QStandardPaths::findExecutable(QStringLiteral("update-desktop-database"));
    if (!tool.isEmpty())
        QProcess::execute(tool, {"-q", dataHome() + "/applications"});
}

} // namespace

int Install::install() {
    out() << "Installing Where in the World " << QCoreApplication::applicationVersion() << "\n";
    bool ok = true;

    // The binary, unless this already is the installed one.
    const QString self = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    if (self != QFileInfo(binPath()).canonicalFilePath()) {
        QFile file(self);
        ok &= file.open(QIODevice::ReadOnly)
              && write(binPath(), file.readAll(),
                       QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner | QFileDevice::ReadGroup
                           | QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::ExeOther);
    }

    // The launcher entry starts the installed binary by its full path, so it
    // works whether or not ~/.local/bin is on PATH.
    QByteArray entry = resource(kName + ".desktop");
    entry.replace("\nExec=" + kName.toUtf8(), "\nExec=" + binPath().toUtf8());
    ok &= write(desktopPath(), entry);

    if (!omarchyIcons().isEmpty()) {
        for (const QString &set : kSets)
            ok &= write(templatePath(set), resource(set + ".svg.tpl"));
        ok &= write(fallbackPath(), resource(kName + ".svg"));
        clearHicolor(false);
        if (runOmarchyIcons())
            out() << "  drew the icon in the current theme's colours\n";
        else
            out() << "  omarchy-theme-set-icons failed; the icon is drawn on the next theme switch\n";
    } else {
        ok &= write(hicolorPath(), resource(kName + ".svg"));
    }
    refreshLauncher();

    if (!qEnvironmentVariable("PATH").split(':').contains(home() + "/.local/bin"))
        out() << "~/.local/bin isn't on your PATH: the launcher works, but to run whereintheworld from a terminal add it.\n";
    out() << (ok ? "Done. Find it in the launcher as Where in the World.\n" : "Finished with errors (see above).\n");
    return ok ? 0 : 1;
}

int Install::uninstall() {
    out() << "Uninstalling Where in the World. Your players, scores and settings are kept.\n";
    remove(desktopPath());
    for (const QString &set : kSets)
        remove(templatePath(set));
    remove(fallbackPath());
    // The hicolor icon: the fixed one this app put there, or Omarchy's link to
    // the drawn one, which redrawing without the template takes away too.
    const QFileInfo hicolor(hicolorPath());
    if (hicolor.isSymLink() && hicolor.symLinkTarget().contains("/omarchy/current/icons/"))
        runOmarchyIcons();
    else
        clearHicolor(true);
    remove(binPath());
    refreshLauncher();
    out() << "Done.\n";
    return 0;
}
