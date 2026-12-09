#include "DesktopItemsModel.h"

#include "DesktopAppModel.h"
#include "DesktopEntryLocale.h"

#include <QDBusInterface>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

#include <algorithm>

DesktopItemsModel::DesktopItemsModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_directoryPath(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation))
{
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &DesktopItemsModel::reload);
    resetWatch();
    reload();
}

void DesktopItemsModel::setDirectoryPath(const QString &path)
{
    if (m_directoryPath == path) {
        return;
    }
    m_directoryPath = path;
    resetWatch();
    Q_EMIT directoryPathChanged();
    reload();
}

void DesktopItemsModel::resetWatch()
{
    const QStringList watched = m_watcher.directories();
    if (!watched.isEmpty()) {
        m_watcher.removePaths(watched);
    }
    if (!m_directoryPath.isEmpty() && QDir(m_directoryPath).exists()) {
        m_watcher.addPath(m_directoryPath);
    }
}

int DesktopItemsModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.size();
}

QVariant DesktopItemsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const DesktopItemEntry &item = m_items.at(index.row());
    switch (role) {
    case NameRole: return item.name;
    case FilePathRole: return item.filePath;
    case IconNameRole: return item.iconName;
    case IsDirectoryRole: return item.isDirectory;
    case IsDesktopFileRole: return item.isDesktopFile;
    default: return {};
    }
}

QHash<int, QByteArray> DesktopItemsModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {FilePathRole, "filePath"},
        {IconNameRole, "iconName"},
        {IsDirectoryRole, "isDirectory"},
        {IsDesktopFileRole, "isDesktopFile"},
    };
}

DesktopItemEntry DesktopItemsModel::entryFromFileInfo(const QString &filePath, bool isDir)
{
    QFileInfo info(filePath);
    DesktopItemEntry entry;
    entry.filePath = info.absoluteFilePath();
    entry.isDirectory = isDir;
    entry.name = info.fileName();

    if (isDir) {
        entry.iconName = QStringLiteral("folder");
        return entry;
    }

    if (info.suffix().compare(QStringLiteral("desktop"), Qt::CaseInsensitive) == 0) {
        QFile f(entry.filePath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&f);
            bool inDesktopEntry = false;
            bool hidden = false;
            QString localizedName;
            int localizedRank = 0;
            QString baseName;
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
                const QString val = line.mid(eq + 1).trimmed();
                if (key == QStringLiteral("Name") && baseName.isEmpty()) {
                    baseName = val;
                } else if (const int rank = desktopEntryLocaleRank(key, QStringLiteral("Name")); rank > localizedRank) {
                    localizedRank = rank;
                    localizedName = val;
                } else if (key == QStringLiteral("Icon") && entry.iconName.isEmpty()) {
                    entry.iconName = val;
                } else if (key == QStringLiteral("Exec") && entry.execCommand.isEmpty()) {
                    entry.execCommand = val;
                } else if (key == QStringLiteral("Path") && entry.workingDir.isEmpty()) {
                    entry.workingDir = val;
                } else if (key == QStringLiteral("Hidden")) {
                    hidden = (val.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
                }
            }
            if (hidden) {
                return {};
            }
            entry.isDesktopFile = true;
            if (!localizedName.isEmpty()) {
                entry.name = localizedName;
            } else if (!baseName.isEmpty()) {
                entry.name = baseName;
            } else {
                entry.name = info.completeBaseName();
            }
            if (entry.iconName.isEmpty()) {
                entry.iconName = QStringLiteral("application-x-executable");
            }
            return entry;
        }
    }

    static const QMimeDatabase mimeDb;
    const QMimeType mime = mimeDb.mimeTypeForFile(info);
    entry.iconName = mime.iconName().isEmpty() ? QStringLiteral("text-x-generic") : mime.iconName();
    return entry;
}

void DesktopItemsModel::reload()
{
    QVector<DesktopItemEntry> loaded;
    if (!m_directoryPath.isEmpty()) {
        QDir dir(m_directoryPath);
        if (dir.exists()) {
            const QFileInfoList entries = dir.entryInfoList(
                QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
            loaded.reserve(entries.size());
            for (const QFileInfo &info : entries) {
                const DesktopItemEntry item = entryFromFileInfo(info.absoluteFilePath(), info.isDir());
                if (!item.filePath.isEmpty()) {
                    loaded.append(item);
                }
            }
            std::sort(loaded.begin(), loaded.end(), [](const DesktopItemEntry &a, const DesktopItemEntry &b) {
                if (a.isDirectory != b.isDirectory) {
                    return a.isDirectory;
                }
                if (a.isDesktopFile != b.isDesktopFile) {
                    return a.isDesktopFile;
                }
                return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
            });
        }
    }

    beginResetModel();
    m_items = std::move(loaded);
    endResetModel();
    Q_EMIT countChanged();
}

bool DesktopItemsModel::openIndex(int row) const
{
    if (row < 0 || row >= m_items.size()) {
        return false;
    }
    const DesktopItemEntry &item = m_items.at(row);
    // Like Plasma and GNOME, only launch .desktop files the user marked as executable: a launcher
    // dropped or downloaded into the folder must not run its Exec line on a double click.
    if (item.isDesktopFile && !item.execCommand.isEmpty() && QFileInfo(item.filePath).isExecutable()) {
        QStringList args = DesktopAppModel::cleanExecArgs(item.execCommand);
        if (!args.isEmpty()) {
            const QString program = args.takeFirst();
            return QProcess::startDetached(program, args, item.workingDir);
        }
    }
    return QDesktopServices::openUrl(QUrl::fromLocalFile(item.filePath));
}

bool DesktopItemsModel::createFolder(const QString &baseName)
{
    if (m_directoryPath.isEmpty()) {
        return false;
    }
    QDir dir(m_directoryPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        return false;
    }
    // A folder name is one path component: never let it climb out of the watched directory.
    QString stem = baseName.trimmed();
    stem.replace(QLatin1Char('/'), QLatin1Char('-'));
    if (stem.isEmpty() || stem == QStringLiteral(".") || stem == QStringLiteral("..")) {
        stem = QStringLiteral("Nouveau dossier");
    }
    QString candidate = stem;
    for (int n = 2; dir.exists(candidate); ++n) {
        candidate = QStringLiteral("%1 %2").arg(stem).arg(n);
    }
    if (!dir.mkdir(candidate)) {
        return false;
    }
    reload();
    return true;
}

void DesktopItemsModel::openOverview() const
{
    QDBusInterface accel(QStringLiteral("org.kde.kglobalaccel"), QStringLiteral("/component/kwin"),
                         QStringLiteral("org.kde.kglobalaccel.Component"));
    if (accel.isValid()) {
        accel.asyncCall(QStringLiteral("invokeShortcut"), QStringLiteral("Overview"));
    }
}
