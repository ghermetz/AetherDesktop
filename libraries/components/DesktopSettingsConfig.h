#pragma once

#include "DesktopEntryLocale.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtGlobal>

#include <algorithm>

/// Pure helpers behind the settings window: what it accepts and what it finds, kept apart from D-Bus and
/// files so that they can be tested.

/// KWin names an input device "event<number>"; the name becomes part of a D-Bus object path.
inline bool isKwinInputDeviceName(const QString &sysName)
{
    static const QRegularExpression re(QStringLiteral("^event[0-9]{1,6}$"));
    return re.match(sysName).hasMatch();
}

/// An autostart entry is a plain file name inside ~/.config/autostart: never a path.
inline bool isSafeAutostartFileName(const QString &fileName)
{
    return fileName.endsWith(QStringLiteral(".desktop")) && fileName.size() > 8
        && !fileName.startsWith(QLatin1Char('.')) && !fileName.contains(QLatin1Char('/'))
        && !fileName.contains(QLatin1Char('\\')) && !fileName.contains(QLatin1Char('\0'));
}

inline double boundedPointerSpeed(double speed) { return qBound(-1.0, speed, 1.0); }

inline int boundedCursorSize(int size)
{
    static const int sizes[] = {16, 24, 32, 48, 64, 96};
    int best = sizes[0];
    for (const int s : sizes) {
        if (qAbs(s - size) < qAbs(best - size)) best = s;
    }
    return best;
}

/// Night Light colour temperature in kelvin, as KWin accepts it.
inline int boundedNightTemperature(int kelvin) { return qBound(1000, kelvin, 6500); }

/// Cursor themes found in the icon directories: a theme is a directory that holds a "cursors" folder.
/// Each entry is {id, name}; the name comes from index.theme when it has one.
inline QVariantList discoverCursorThemes(const QStringList &iconDirs)
{
    QVariantList themes;
    QStringList seen;
    for (const QString &dirPath : iconDirs) {
        const QDir dir(dirPath);
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
        for (const QString &id : entries) {
            if (seen.contains(id) || !QFileInfo(dir.filePath(id + QStringLiteral("/cursors"))).isDir()) {
                continue;
            }
            seen.append(id);
            QString name = id;
            const QString indexPath = dir.filePath(id + QStringLiteral("/index.theme"));
            if (QFileInfo::exists(indexPath)) {
                const QString declared = QSettings(indexPath, QSettings::IniFormat)
                                             .value(QStringLiteral("Icon Theme/Name")).toString();
                if (!declared.isEmpty()) name = declared;
            }
            themes.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}});
        }
    }
    std::sort(themes.begin(), themes.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("name")).toString().localeAwareCompare(
                   b.toMap().value(QStringLiteral("name")).toString()) < 0;
    });
    return themes;
}

/// True when the 12-hour clock is the session's short time format ("h:mm AP" and similar).
inline bool timeFormatIsTwelveHour(const QString &shortTimeFormat)
{
    return shortTimeFormat.contains(QStringLiteral("AP"), Qt::CaseInsensitive)
        || shortTimeFormat.contains(QLatin1Char('a'));
}

/// A wallpaper the user picked: a regular image file of a type the wallpaper window decodes, of a sane size.
inline bool isUsableWallpaperFile(const QString &path)
{
    const QFileInfo info(path);
    static const QStringList types = {QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("png"),
                                      QStringLiteral("webp"), QStringLiteral("bmp")};
    return info.isFile() && info.isReadable() && types.contains(info.suffix().toLower())
        && info.size() > 0 && info.size() <= 100 * 1024 * 1024;
}

/// The file types a default application can be chosen for, with their label in the window. The mime type is
/// handed to xdg-mime, so only these are accepted.
struct DefaultAppRole
{
    const char *mime;
    const char *label;
};

inline const QList<DefaultAppRole> &defaultAppRoleTable()
{
    static const QList<DefaultAppRole> roles = {
        {"x-scheme-handler/https", "Navigateur web"},
        {"inode/directory", "Gestionnaire de fichiers"},
        {"text/plain", "Éditeur de texte"},
        {"x-scheme-handler/mailto", "Courriel"},
        {"video/mp4", "Lecteur de vidéos"},
        {"audio/mpeg", "Lecteur de musique"},
        {"image/png", "Visionneuse d'images"},
        {"application/pdf", "Lecteur de PDF"},
    };
    return roles;
}

inline bool isKnownDefaultMime(const QString &mime)
{
    for (const DefaultAppRole &role : defaultAppRoleTable()) {
        if (mime == QLatin1String(role.mime)) return true;
    }
    return false;
}

/// Reads the text of a .desktop file: {name, icon, mimes} for an application that is shown in menus, or an
/// empty map for anything else (hidden, not an application).
inline QVariantMap parseApplicationEntry(const QString &contents)
{
    bool inEntry = false;
    bool isApplication = true;
    bool hidden = false;
    QString name, icon;
    int nameRank = 0;
    QStringList mimes;
    for (const QString &rawLine : contents.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inEntry = (line == QStringLiteral("[Desktop Entry]"));
            continue;
        }
        if (!inEntry) continue;
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) continue;
        const QString key = line.left(eq).trimmed();
        const QString value = line.mid(eq + 1).trimmed();
        if (key == QStringLiteral("Type")) isApplication = (value == QStringLiteral("Application"));
        else if (key == QStringLiteral("NoDisplay") || key == QStringLiteral("Hidden")) {
            if (value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0) hidden = true;
        }
        else if (key == QStringLiteral("Icon")) icon = value;
        else if (key == QStringLiteral("MimeType")) mimes = value.split(QLatin1Char(';'), Qt::SkipEmptyParts);
        else if (key == QStringLiteral("Name") && nameRank == 0 && name.isEmpty()) name = value;
        else if (const int rank = desktopEntryLocaleRank(key, QStringLiteral("Name")); rank > nameRank) {
            nameRank = rank;
            name = value;
        }
    }
    if (!isApplication || hidden || name.isEmpty()) return {};
    return QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("icon"), icon}, {QStringLiteral("mimes"), mimes}};
}
