#pragma once

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QQmlEngine>
#include <QString>
#include <QVector>

struct DesktopItemEntry
{
    QString name;
    QString filePath;
    QString iconName;
    QString execCommand;
    QString workingDir;
    bool isDirectory = false;
    bool isDesktopFile = false;
};

/**
 * @brief Lists files, folders and .desktop shortcuts from the user's Desktop directory.
 *
 * Watches the directory with QFileSystemWatcher so changes made by file managers or browsers
 * appear immediately on the desktop surface.
 */
class DesktopItemsModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString directoryPath READ directoryPath WRITE setDirectoryPath NOTIFY directoryPathChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        FilePathRole,
        IconNameRole,
        IsDirectoryRole,
        IsDesktopFileRole
    };
    Q_ENUM(Roles)

    explicit DesktopItemsModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString directoryPath() const { return m_directoryPath; }
    void setDirectoryPath(const QString &path);

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool openIndex(int row) const;
    Q_INVOKABLE bool createFolder(const QString &baseName = QStringLiteral("Nouveau dossier"));
    Q_INVOKABLE void openOverview() const;

Q_SIGNALS:
    void directoryPathChanged();
    void countChanged();

private:
    void resetWatch();
    static DesktopItemEntry entryFromFileInfo(const QString &filePath, bool isDir);

    QString m_directoryPath;
    QFileSystemWatcher m_watcher;
    QVector<DesktopItemEntry> m_items;
};
