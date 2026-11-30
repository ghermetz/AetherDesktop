#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

/**
 * @brief Asynchronous multi-backend package & repository manager (DNF, Flatpak, Snap).
 */
class StoreBackend : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QVariantList updatesList READ updatesList NOTIFY updatesListChanged)
    Q_PROPERTY(QVariantList installedList READ installedList NOTIFY installedListChanged)
    Q_PROPERTY(QVariantList reposList READ reposList NOTIFY reposListChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(bool hasDnf READ hasDnf CONSTANT)
    Q_PROPERTY(bool hasFlatpak READ hasFlatpak CONSTANT)
    Q_PROPERTY(bool hasSnap READ hasSnap CONSTANT)

public:
    explicit StoreBackend(QObject *parent = nullptr);

    bool busy() const;
    QString statusMessage() const;
    QVariantList updatesList() const;
    QVariantList installedList() const;
    QVariantList reposList() const;
    QVariantList searchResults() const;

    bool hasDnf() const;
    bool hasFlatpak() const;
    bool hasSnap() const;

    Q_INVOKABLE void refreshUpdates();
    Q_INVOKABLE void refreshInstalled();
    Q_INVOKABLE void refreshRepos();
    Q_INVOKABLE void searchApps(const QString &query);
    Q_INVOKABLE void installApp(const QString &source, const QString &appId);
    Q_INVOKABLE void removeApp(const QString &source, const QString &appId);
    Q_INVOKABLE bool isInstalledApp(const QString &appId, const QString &name = {}, const QString &iconOrCmd = {}) const;
    Q_INVOKABLE void updateAll();
    Q_INVOKABLE void addFlatpakRemote(const QString &name, const QString &url);
    Q_INVOKABLE void enableCoprRepo(const QString &coprSlug);

    // Pure parsing helpers (unit-tested)
    static QVariantList parseDnfUpdates(const QString &output);
    static QVariantList parseFlatpakUpdates(const QString &output);
    static QVariantList parseSnapUpdates(const QString &output);
    static QVariantList parseFlatpakSearch(const QString &output);

    // Checks for the two free-text fields of the "Dépôts" page. Both values end up in argv, one of them
    // in a command run as root (pkexec dnf copr enable): a leading "-" would be read as an option.
    static bool isValidFlatpakRemoteName(const QString &name);
    static bool isValidRepoUrl(const QString &url);
    static bool isValidCoprSlug(const QString &slug);

Q_SIGNALS:
    void busyChanged();
    void statusMessageChanged();
    void updatesListChanged();
    void installedListChanged();
    void reposListChanged();
    void searchResultsChanged();

private:
    void setBusy(bool busy, const QString &message = {});
    void runCommandAsync(const QString &program,
                         const QStringList &args,
                         const std::function<void(int, const QString &, const QString &)> &onFinished);

    bool m_busy = false;
    int m_pendingTasks = 0;
    QString m_statusMessage;
    QVariantList m_updatesList;
    QVariantList m_installedList;
    QVariantList m_reposList;
    QVariantList m_searchResults;

    bool m_hasDnf = false;
    bool m_hasFlatpak = false;
    bool m_hasSnap = false;
};
