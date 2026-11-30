#pragma once

#include <QAbstractListModel>
#include <QQmlEngine>
#include <QStringList>

struct DesktopAppEntry
{
    QString id;
    QString name;
    QString genericName;
    QString iconName;
    QString execCommand;
    QString categories;
    bool isWaydroid = false;
};

/**
 * @brief Discovers installed Freedesktop .desktop apps (system, Flatpak, Waydroid).
 */
class DesktopAppModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(bool waydroidOnly READ waydroidOnly WRITE setWaydroidOnly NOTIFY waydroidOnlyChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        GenericNameRole,
        IconNameRole,
        ExecCommandRole,
        CategoriesRole,
        IsWaydroidRole
    };
    Q_ENUM(Roles)

    explicit DesktopAppModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString filterText() const;
    void setFilterText(const QString &text);

    bool waydroidOnly() const;
    void setWaydroidOnly(bool only);

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool launchIndex(int row) const;

Q_SIGNALS:
    void filterTextChanged();
    void waydroidOnlyChanged();
    void countChanged();

private:
    void applyFilter();
    static DesktopAppEntry parseDesktopFile(const QString &filePath);
    static QStringList cleanExecArgs(const QString &execLine);

    QList<DesktopAppEntry> m_allApps;
    QList<DesktopAppEntry> m_filteredApps;
    QString m_filterText;
    bool m_waydroidOnly = false;
};
