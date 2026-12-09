#include "DesktopAppModel.h"
#include "DesktopEntryLocale.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>

DesktopAppModel::DesktopAppModel(QObject *parent)
    : QAbstractListModel(parent)
{
    reload();
}

int DesktopAppModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_filteredApps.size();
}

QVariant DesktopAppModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_filteredApps.size()) {
        return {};
    }
    const auto &app = m_filteredApps.at(index.row());
    switch (role) {
    case IdRole: return app.id;
    case NameRole: return app.name;
    case GenericNameRole: return app.genericName;
    case IconNameRole: return app.iconName;
    case ExecCommandRole: return app.execCommand;
    case CategoriesRole: return app.categories;
    case IsWaydroidRole: return app.isWaydroid;
    default: return {};
    }
}

QHash<int, QByteArray> DesktopAppModel::roleNames() const
{
    return {
        {IdRole, "appId"},
        {NameRole, "name"},
        {GenericNameRole, "genericName"},
        {IconNameRole, "iconName"},
        {ExecCommandRole, "execCommand"},
        {CategoriesRole, "categories"},
        {IsWaydroidRole, "isWaydroid"},
    };
}

QString DesktopAppModel::filterText() const { return m_filterText; }

void DesktopAppModel::setFilterText(const QString &text)
{
    if (m_filterText == text) {
        return;
    }
    m_filterText = text;
    Q_EMIT filterTextChanged();
    applyFilter();
}

bool DesktopAppModel::waydroidOnly() const { return m_waydroidOnly; }

void DesktopAppModel::setWaydroidOnly(bool only)
{
    if (m_waydroidOnly == only) {
        return;
    }
    m_waydroidOnly = only;
    Q_EMIT waydroidOnlyChanged();
    applyFilter();
}

void DesktopAppModel::reload()
{
    m_allApps.clear();
    QSet<QString> seenIds;

    QStringList searchDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QString home = QDir::homePath();
    searchDirs.prepend(home + QStringLiteral("/.local/share/applications"));
    searchDirs.append(home + QStringLiteral("/.local/share/flatpak/exports/share/applications"));
    searchDirs.append(QStringLiteral("/var/lib/flatpak/exports/share/applications"));
    searchDirs.append(QStringLiteral("/usr/local/share/applications"));
    searchDirs.append(QStringLiteral("/usr/share/applications"));

    for (const QString &dirPath : searchDirs) {
        QDir dir(dirPath);
        if (!dir.exists()) {
            continue;
        }
        QDirIterator it(dirPath, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString filePath = it.next();
            const QString id = QFileInfo(filePath).fileName();
            if (seenIds.contains(id)) {
                continue;
            }
            const DesktopAppEntry entry = parseDesktopFile(filePath);
            if (!entry.name.isEmpty() && !entry.execCommand.isEmpty()) {
                seenIds.insert(id);
                m_allApps.append(entry);
            }
        }
    }

    std::sort(m_allApps.begin(), m_allApps.end(), [](const DesktopAppEntry &a, const DesktopAppEntry &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });

    applyFilter();
}

void DesktopAppModel::applyFilter()
{
    beginResetModel();
    m_filteredApps.clear();
    const QString query = m_filterText.trimmed().toLower();
    for (const auto &app : m_allApps) {
        if (m_waydroidOnly && !app.isWaydroid) {
            continue;
        }
        if (query.isEmpty()
            || app.name.toLower().contains(query)
            || app.genericName.toLower().contains(query)
            || app.categories.toLower().contains(query)
            || app.id.toLower().contains(query)) {
            m_filteredApps.append(app);
        }
    }
    endResetModel();
    Q_EMIT countChanged();
}

bool DesktopAppModel::launchIndex(int row) const
{
    if (row < 0 || row >= m_filteredApps.size()) {
        return false;
    }
    const QStringList args = cleanExecArgs(m_filteredApps.at(row).execCommand);
    if (args.isEmpty()) {
        return false;
    }
    const QString program = args.first();
    return QProcess::startDetached(program, args.mid(1));
}

DesktopAppEntry DesktopAppModel::parseDesktopFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }

    DesktopAppEntry entry;
    entry.id = QFileInfo(filePath).fileName();
    entry.isWaydroid = entry.id.startsWith(QStringLiteral("waydroid."), Qt::CaseInsensitive);

    bool inDesktopEntry = false;
    bool noDisplay = false;
    bool hidden = false;
    bool terminal = false;
    int nameRank = 0;
    int genericRank = 0;
    QString type;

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
        const int eqIdx = line.indexOf(QLatin1Char('='));
        if (eqIdx <= 0) {
            continue;
        }
        const QString key = line.left(eqIdx).trimmed();
        const QString val = line.mid(eqIdx + 1).trimmed();

        if (key == QStringLiteral("Type")) {
            type = val;
        } else if (key == QStringLiteral("NoDisplay")) {
            noDisplay = (val.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
        } else if (key == QStringLiteral("Hidden")) {
            hidden = (val.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
        } else if (key == QStringLiteral("Terminal")) {
            terminal = (val.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
        } else if (key == QStringLiteral("Name") && entry.name.isEmpty()) {
            entry.name = val;
        } else if (const int rank = desktopEntryLocaleRank(key, QStringLiteral("Name")); rank > nameRank) {
            nameRank = rank;
            entry.name = val;
        } else if (key == QStringLiteral("GenericName") && entry.genericName.isEmpty()) {
            entry.genericName = val;
        } else if (const int rank = desktopEntryLocaleRank(key, QStringLiteral("GenericName")); rank > genericRank) {
            genericRank = rank;
            entry.genericName = val;
        } else if (key == QStringLiteral("Icon")) {
            entry.iconName = val;
        } else if (key == QStringLiteral("Exec")) {
            entry.execCommand = val;
        } else if (key == QStringLiteral("Categories")) {
            entry.categories = val;
            if (val.contains(QStringLiteral("Waydroid"), Qt::CaseInsensitive)) {
                entry.isWaydroid = true;
            }
        }
    }

    if (type != QStringLiteral("Application") || noDisplay || hidden || entry.execCommand.isEmpty()) {
        return {};
    }
    if (entry.execCommand.contains(QStringLiteral("waydroid"), Qt::CaseInsensitive)) {
        entry.isWaydroid = true;
    }
    if (terminal && !entry.execCommand.startsWith(QStringLiteral("konsole"))) {
        entry.execCommand = QStringLiteral("konsole -e ") + entry.execCommand;
    }
    return entry;
}

QStringList DesktopAppModel::cleanExecArgs(const QString &execLine)
{
    QStringList raw = QProcess::splitCommand(execLine);
    QStringList cleaned;
    cleaned.reserve(raw.size());
    for (const QString &part : raw) {
        if (part.size() == 2 && part.startsWith(QLatin1Char('%'))) {
            continue;
        }
        if (part.startsWith(QLatin1String("@@")) || part == QLatin1String("--file-forwarding")) {
            continue;
        }
        cleaned.append(part);
    }
    return cleaned;
}
