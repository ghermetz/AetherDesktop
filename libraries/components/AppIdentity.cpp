#include "AppIdentity.h"

#include "DesktopEntryLocale.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

AppIdentityIndex::AppIdentityIndex(const QStringList &searchDirs)
    : m_dirs(searchDirs.isEmpty() ? defaultSearchDirs() : searchDirs)
{
    rebuild();
}

QStringList AppIdentityIndex::defaultSearchDirs()
{
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QString home = QDir::homePath();
    const QStringList extra = {
        home + QStringLiteral("/.local/share/applications"),
        home + QStringLiteral("/.local/share/flatpak/exports/share/applications"),
        QStringLiteral("/var/lib/flatpak/exports/share/applications"),
        QStringLiteral("/usr/local/share/applications"),
        QStringLiteral("/usr/share/applications"),
    };
    for (const QString &dir : extra) {
        if (!dirs.contains(dir)) {
            dirs.append(dir);
        }
    }
    return dirs;
}

AppIdentity AppIdentityIndex::parseDesktopFile(const QString &filePath, QString *startupWmClass)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }

    AppIdentity identity;
    QString type;
    QString localizedName;
    int localizedRank = 0;
    bool hidden = false;
    bool inDesktopEntry = false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('['))) {
            inDesktopEntry = (line == QStringLiteral("[Desktop Entry]"));
            continue;
        }
        if (!inDesktopEntry) {
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        const QString value = line.mid(eq + 1).trimmed();
        if (key == QStringLiteral("Type")) {
            type = value;
        } else if (key == QStringLiteral("Name")) {
            identity.name = value;
        } else if (const int rank = desktopEntryLocaleRank(key, QStringLiteral("Name")); rank > localizedRank) {
            localizedRank = rank;
            localizedName = value;
        } else if (key == QStringLiteral("Icon")) {
            identity.iconName = value;
        } else if (key == QStringLiteral("Hidden")) {
            hidden = value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
        } else if (key == QStringLiteral("StartupWMClass") && startupWmClass) {
            *startupWmClass = value;
        }
    }

    // NoDisplay entries are kept on purpose: helper windows (portals, dialogs) still deserve their name.
    if (type != QStringLiteral("Application") || hidden || identity.name.isEmpty()) {
        return {};
    }
    if (!localizedName.isEmpty()) {
        identity.name = localizedName;
    }
    identity.desktopId = QFileInfo(filePath).fileName();
    return identity;
}

void AppIdentityIndex::rebuild()
{
    m_byId.clear();
    m_byWmClass.clear();
    for (const QString &dirPath : std::as_const(m_dirs)) {
        if (!QDir(dirPath).exists()) {
            continue;
        }
        QDirIterator it(dirPath, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString filePath = it.next();
            QString key = QFileInfo(filePath).fileName().toLower();
            key.chop(8); // ".desktop"
            if (m_byId.contains(key)) {
                continue; // the first directory wins, as in the XDG lookup order
            }
            QString wmClass;
            const AppIdentity identity = parseDesktopFile(filePath, &wmClass);
            if (identity.desktopId.isEmpty()) {
                continue;
            }
            m_byId.insert(key, identity);
            if (!wmClass.isEmpty() && !m_byWmClass.contains(wmClass.toLower())) {
                m_byWmClass.insert(wmClass.toLower(), identity);
            }
        }
    }
    m_builtAt = QDateTime::currentDateTimeUtc();
}

void AppIdentityIndex::refresh()
{
    rebuild();
}

AppIdentity AppIdentityIndex::lookup(const QString &appId)
{
    QString key = appId.trimmed().toLower();
    if (key.endsWith(QStringLiteral(".desktop"))) {
        key.chop(8);
    }
    if (key.isEmpty()) {
        return {};
    }

    for (int attempt = 0; attempt < 2; ++attempt) {
        if (const auto it = m_byId.constFind(key); it != m_byId.constEnd()) {
            return it.value();
        }
        if (const auto it = m_byWmClass.constFind(key); it != m_byWmClass.constEnd()) {
            return it.value();
        }
        // Reverse-domain ids whose .desktop file only keeps the last segment (org.example.foo -> foo.desktop).
        const QString last = key.section(QLatin1Char('.'), -1);
        if (last != key) {
            if (const auto it = m_byId.constFind(last); it != m_byId.constEnd()) {
                return it.value();
            }
        }
        if (attempt == 0 && m_builtAt.secsTo(QDateTime::currentDateTimeUtc()) >= 10) {
            rebuild();
            continue;
        }
        break;
    }
    return {};
}
