#include "StoreBackend.h"

#include <QProcess>
#include <QRegularExpression>
#include <QUrl>
#include <QStandardPaths>
#include <QVariantMap>

StoreBackend::StoreBackend(QObject *parent)
    : QObject(parent)
    , m_hasDnf(!QStandardPaths::findExecutable(QStringLiteral("dnf")).isEmpty())
    , m_hasFlatpak(!QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty())
    , m_hasSnap(!QStandardPaths::findExecutable(QStringLiteral("snap")).isEmpty())
{
}

bool StoreBackend::busy() const { return m_busy; }
QString StoreBackend::statusMessage() const { return m_statusMessage; }
QVariantList StoreBackend::updatesList() const { return m_updatesList; }
QVariantList StoreBackend::installedList() const { return m_installedList; }
QVariantList StoreBackend::reposList() const { return m_reposList; }
QVariantList StoreBackend::searchResults() const { return m_searchResults; }
bool StoreBackend::hasDnf() const { return m_hasDnf; }
bool StoreBackend::hasFlatpak() const { return m_hasFlatpak; }
bool StoreBackend::hasSnap() const { return m_hasSnap; }

void StoreBackend::setBusy(bool busy, const QString &message)
{
    if (m_busy != busy) {
        m_busy = busy;
        Q_EMIT busyChanged();
    }
    if (!message.isEmpty() && m_statusMessage != message) {
        m_statusMessage = message;
        Q_EMIT statusMessageChanged();
    }
}

void StoreBackend::runCommandAsync(
    const QString &program,
    const QStringList &args,
    const std::function<void(int, const QString &, const QString &)> &onFinished)
{
    auto *proc = new QProcess(this);
    m_pendingTasks++;
    setBusy(true);

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, onFinished](int exitCode, QProcess::ExitStatus) {
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput());
        const QString stderrText = QString::fromUtf8(proc->readAllStandardError());
        proc->deleteLater();

        onFinished(exitCode, stdoutText, stderrText);

        m_pendingTasks = qMax(0, m_pendingTasks - 1);
        if (m_pendingTasks == 0) {
            setBusy(false);
        }
    });

    proc->start(program, args);
}

void StoreBackend::refreshUpdates()
{
    m_updatesList.clear();
    Q_EMIT updatesListChanged();
    setBusy(true, tr("Recherche des mises à jour système, Flatpak et Snap..."));

    if (m_hasDnf) {
        runCommandAsync(QStringLiteral("dnf"),
                        {QStringLiteral("check-update"), QStringLiteral("-q")},
                        [this](int, const QString &out, const QString &) {
            m_updatesList.append(parseDnfUpdates(out));
            Q_EMIT updatesListChanged();
            m_statusMessage = tr("%1 mise(s) à jour détectée(s)").arg(m_updatesList.size());
            Q_EMIT statusMessageChanged();
        });
    }

    if (m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("remote-ls"), QStringLiteral("--updates"),
                         QStringLiteral("--columns=name,application,version")},
                        [this](int, const QString &out, const QString &) {
            m_updatesList.append(parseFlatpakUpdates(out));
            Q_EMIT updatesListChanged();
            m_statusMessage = tr("%1 mise(s) à jour détectée(s)").arg(m_updatesList.size());
            Q_EMIT statusMessageChanged();
        });
    }

    if (m_hasSnap) {
        runCommandAsync(QStringLiteral("snap"),
                        {QStringLiteral("refresh"), QStringLiteral("--list")},
                        [this](int, const QString &out, const QString &) {
            m_updatesList.append(parseSnapUpdates(out));
            Q_EMIT updatesListChanged();
            m_statusMessage = tr("%1 mise(s) à jour détectée(s)").arg(m_updatesList.size());
            Q_EMIT statusMessageChanged();
        });
    }
}

void StoreBackend::refreshInstalled()
{
    m_installedList.clear();
    Q_EMIT installedListChanged();
    setBusy(true, tr("Chargement des applications installées..."));

    if (m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("list"), QStringLiteral("--app"),
                         QStringLiteral("--columns=name,application,version")},
                        [this](int, const QString &out, const QString &) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList cols = line.split(QLatin1Char('\t'));
                if (cols.size() >= 2) {
                    m_installedList.append(QVariantMap{
                        {QStringLiteral("name"), cols.at(0).trimmed()},
                        {QStringLiteral("id"), cols.at(1).trimmed()},
                        {QStringLiteral("version"), cols.size() > 2 ? cols.at(2).trimmed() : QString()},
                        {QStringLiteral("source"), QStringLiteral("Flatpak")}
                    });
                }
            }
            Q_EMIT installedListChanged();
            m_statusMessage = tr("%1 application(s) Flatpak/Snap listée(s)").arg(m_installedList.size());
            Q_EMIT statusMessageChanged();
        });
    }

    if (m_hasSnap) {
        runCommandAsync(QStringLiteral("snap"),
                        {QStringLiteral("list")},
                        [this](int code, const QString &out, const QString &) {
            if (code != 0) return;
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (int i = 1; i < lines.size(); ++i) {
                const QStringList cols = lines.at(i).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
                if (cols.size() >= 2) {
                    m_installedList.append(QVariantMap{
                        {QStringLiteral("name"), cols.at(0)},
                        {QStringLiteral("id"), cols.at(0)},
                        {QStringLiteral("version"), cols.at(1)},
                        {QStringLiteral("source"), QStringLiteral("Snap")}
                    });
                }
            }
            Q_EMIT installedListChanged();
        });
    }
}

bool StoreBackend::isInstalledApp(const QString &appId, const QString &name, const QString &iconOrCmd) const
{
    const QString lowId = appId.toLower();
    const QString lowName = name.toLower();
    for (const QVariant &v : m_installedList) {
        const QVariantMap m = v.toMap();
        const QString mId = m.value(QStringLiteral("id")).toString().toLower();
        const QString mName = m.value(QStringLiteral("name")).toString().toLower();
        if ((!lowId.isEmpty() && mId == lowId) || (!lowName.isEmpty() && mName == lowName)) {
            return true;
        }
    }

    // Check RPM / native .desktop entries (e.g., steam.desktop, firefox.desktop, etc.)
    const QStringList candidates = {appId, iconOrCmd, lowName};
    for (const QString &cand : candidates) {
        if (cand.isEmpty()) continue;
        QString desktop = cand;
        if (!desktop.endsWith(QStringLiteral(".desktop"))) {
            desktop += QStringLiteral(".desktop");
        }
        if (!QStandardPaths::locate(QStandardPaths::ApplicationsLocation, desktop).isEmpty()) {
            return true;
        }
    }

    if (!iconOrCmd.isEmpty() && !QStandardPaths::findExecutable(iconOrCmd).isEmpty()) {
        return true;
    }
    return false;
}

void StoreBackend::refreshRepos()
{
    m_reposList.clear();
    Q_EMIT reposListChanged();
    setBusy(true, tr("Lecture des dépôts DNF et Flatpak..."));

    if (m_hasDnf) {
        runCommandAsync(QStringLiteral("dnf"),
                        {QStringLiteral("repolist"), QStringLiteral("--enabled"), QStringLiteral("-q")},
                        [this](int, const QString &out, const QString &) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (int i = 1; i < lines.size(); ++i) {
                const QString line = lines.at(i).trimmed();
                const int sep = line.indexOf(QLatin1Char(' '));
                const QString id = sep > 0 ? line.left(sep).trimmed() : line;
                const QString name = sep > 0 ? line.mid(sep + 1).trimmed() : id;
                m_reposList.append(QVariantMap{
                    {QStringLiteral("id"), id},
                    {QStringLiteral("name"), name},
                    {QStringLiteral("type"), QStringLiteral("DNF")}
                });
            }
            Q_EMIT reposListChanged();
            m_statusMessage = tr("%1 dépôt(s) actif(s)").arg(m_reposList.size());
            Q_EMIT statusMessageChanged();
        });
    }

    if (m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("remotes"), QStringLiteral("--columns=name,title,url")},
                        [this](int, const QString &out, const QString &) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList cols = line.split(QLatin1Char('\t'));
                if (!cols.isEmpty()) {
                    m_reposList.append(QVariantMap{
                        {QStringLiteral("id"), cols.at(0).trimmed()},
                        {QStringLiteral("name"), cols.size() > 1 ? cols.at(1).trimmed() : cols.at(0).trimmed()},
                        {QStringLiteral("type"), QStringLiteral("Flatpak")}
                    });
                }
            }
            Q_EMIT reposListChanged();
        });
    }
}

void StoreBackend::searchApps(const QString &query)
{
    const QString trimmed = query.trimmed();
    m_searchResults.clear();
    Q_EMIT searchResultsChanged();
    if (trimmed.length() < 2) {
        return;
    }

    setBusy(true, tr("Recherche de « %1 »...").arg(trimmed));

    if (m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("search"), trimmed,
                         QStringLiteral("--columns=name,description,application,version")},
                        [this](int, const QString &out, const QString &) {
            m_searchResults.append(parseFlatpakSearch(out));
            Q_EMIT searchResultsChanged();
            m_statusMessage = tr("%1 résultat(s) trouvé(s)").arg(m_searchResults.size());
            Q_EMIT statusMessageChanged();
        });
    }

    if (m_hasDnf) {
        runCommandAsync(QStringLiteral("dnf"),
                        {QStringLiteral("search"), QStringLiteral("-q"), trimmed},
                        [this](int, const QString &out, const QString &) {
            const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            int added = 0;
            for (const QString &line : lines) {
                if (line.startsWith(QLatin1Char('=')) || line.startsWith(QLatin1Char(' '))) {
                    continue;
                }
                const int colon = line.indexOf(QStringLiteral(" : "));
                if (colon <= 0) continue;
                const QString pkgAndArch = line.left(colon).trimmed();
                const QString pkg = pkgAndArch.section(QLatin1Char('.'), 0, 0);
                const QString desc = line.mid(colon + 3).trimmed();
                m_searchResults.append(QVariantMap{
                    {QStringLiteral("name"), pkg},
                    {QStringLiteral("id"), pkg},
                    {QStringLiteral("description"), desc},
                    {QStringLiteral("source"), QStringLiteral("DNF")}
                });
                if (++added >= 15) break;
            }
            Q_EMIT searchResultsChanged();
            m_statusMessage = tr("%1 résultat(s) trouvé(s)").arg(m_searchResults.size());
            Q_EMIT statusMessageChanged();
        });
    }
}

void StoreBackend::installApp(const QString &source, const QString &appId)
{
    if (appId.isEmpty()) return;
    setBusy(true, tr("Installation de %1 (%2)...").arg(appId, source));

    if (source == QStringLiteral("Flatpak") && m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("install"), QStringLiteral("-y"), appId},
                        [this, appId](int code, const QString &, const QString &err) {
            m_statusMessage = code == 0
                ? tr("%1 installé avec succès.").arg(appId)
                : tr("Échec installation %1 : %2").arg(appId, err.left(120));
            Q_EMIT statusMessageChanged();
            refreshInstalled();
        });
    } else if (source == QStringLiteral("Snap") && m_hasSnap) {
        runCommandAsync(QStringLiteral("pkexec"),
                        {QStringLiteral("snap"), QStringLiteral("install"), appId},
                        [this, appId](int code, const QString &, const QString &err) {
            m_statusMessage = code == 0
                ? tr("%1 installé avec succès.").arg(appId)
                : tr("Échec installation %1 : %2").arg(appId, err.left(120));
            Q_EMIT statusMessageChanged();
            refreshInstalled();
        });
    } else if (source == QStringLiteral("DNF") && m_hasDnf) {
        runCommandAsync(QStringLiteral("pkexec"),
                        {QStringLiteral("dnf"), QStringLiteral("install"), QStringLiteral("-y"), appId},
                        [this, appId](int code, const QString &, const QString &err) {
            m_statusMessage = code == 0
                ? tr("%1 installé avec succès.").arg(appId)
                : tr("Échec installation %1 : %2").arg(appId, err.left(120));
            Q_EMIT statusMessageChanged();
        });
    }
}

void StoreBackend::removeApp(const QString &source, const QString &appId)
{
    if (appId.isEmpty()) return;
    setBusy(true, tr("Suppression de %1...").arg(appId));

    if (source == QStringLiteral("Flatpak") && m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("uninstall"), QStringLiteral("-y"), appId},
                        [this, appId](int code, const QString &, const QString &) {
            m_statusMessage = code == 0 ? tr("%1 supprimé.").arg(appId) : tr("Échec suppression.");
            Q_EMIT statusMessageChanged();
            refreshInstalled();
        });
    } else if (source == QStringLiteral("Snap") && m_hasSnap) {
        runCommandAsync(QStringLiteral("pkexec"),
                        {QStringLiteral("snap"), QStringLiteral("remove"), appId},
                        [this, appId](int code, const QString &, const QString &) {
            m_statusMessage = code == 0 ? tr("%1 supprimé.").arg(appId) : tr("Échec suppression.");
            Q_EMIT statusMessageChanged();
            refreshInstalled();
        });
    }
}

void StoreBackend::updateAll()
{
    setBusy(true, tr("Mise à jour système et applications en cours..."));
    if (m_hasFlatpak) {
        runCommandAsync(QStringLiteral("flatpak"),
                        {QStringLiteral("update"), QStringLiteral("-y")},
                        [this](int, const QString &, const QString &) {
            m_statusMessage = tr("Mises à jour Flatpak terminées.");
            Q_EMIT statusMessageChanged();
        });
    }
    if (m_hasDnf) {
        runCommandAsync(QStringLiteral("pkexec"),
                        {QStringLiteral("dnf"), QStringLiteral("upgrade"), QStringLiteral("-y")},
                        [this](int code, const QString &, const QString &) {
            m_statusMessage = code == 0 ? tr("Système Fedora mis à jour.") : tr("Mise à jour annulée ou échouée.");
            Q_EMIT statusMessageChanged();
            refreshUpdates();
        });
    }
}

void StoreBackend::addFlatpakRemote(const QString &name, const QString &url)
{
    if (!m_hasFlatpak) return;
    if (!isValidFlatpakRemoteName(name) || !isValidRepoUrl(url)) {
        m_statusMessage = tr("Nom ou adresse de dépôt invalide.");
        Q_EMIT statusMessageChanged();
        return;
    }
    setBusy(true, tr("Ajout du dépôt Flatpak %1...").arg(name));
    runCommandAsync(QStringLiteral("flatpak"),
                    {QStringLiteral("remote-add"), QStringLiteral("--if-not-exists"), name.trimmed(), url.trimmed()},
                    [this, name](int code, const QString &, const QString &err) {
        m_statusMessage = code == 0
            ? tr("Dépôt Flatpak %1 ajouté.").arg(name)
            : tr("Erreur dépôt Flatpak : %1").arg(err.left(120));
        Q_EMIT statusMessageChanged();
        refreshRepos();
    });
}

void StoreBackend::enableCoprRepo(const QString &coprSlug)
{
    if (!m_hasDnf) return;
    if (!isValidCoprSlug(coprSlug)) {
        m_statusMessage = tr("Identifiant Copr invalide (attendu : propriétaire/projet).");
        Q_EMIT statusMessageChanged();
        return;
    }
    setBusy(true, tr("Activation du dépôt Copr %1...").arg(coprSlug));
    runCommandAsync(QStringLiteral("pkexec"),
                    {QStringLiteral("dnf"), QStringLiteral("copr"), QStringLiteral("enable"), QStringLiteral("-y"), coprSlug.trimmed()},
                    [this, coprSlug](int code, const QString &, const QString &err) {
        m_statusMessage = code == 0
            ? tr("Dépôt Copr %1 activé.").arg(coprSlug)
            : tr("Erreur Copr : %1").arg(err.left(120));
        Q_EMIT statusMessageChanged();
        refreshRepos();
    });
}

bool StoreBackend::isValidFlatpakRemoteName(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$"));
    return re.match(name.trimmed()).hasMatch();
}

bool StoreBackend::isValidRepoUrl(const QString &url)
{
    const QUrl parsed(url.trimmed());
    return parsed.isValid() && !parsed.host().isEmpty() && parsed.userInfo().isEmpty()
        && (parsed.scheme() == QStringLiteral("https") || parsed.scheme() == QStringLiteral("http"));
}

bool StoreBackend::isValidCoprSlug(const QString &slug)
{
    // owner/project, optionally with sub-groups: group/owner/project
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]*/[A-Za-z0-9][A-Za-z0-9._-]*(?:/[A-Za-z0-9][A-Za-z0-9._-]*)*$"));
    return re.match(slug.trimmed()).hasMatch();
}

QVariantList StoreBackend::parseDnfUpdates(const QString &output)
{
    QVariantList list;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QStringLiteral("Obsoleting"))) {
            continue;
        }
        const QStringList cols = trimmed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (cols.size() >= 3) {
            list.append(QVariantMap{
                {QStringLiteral("name"), cols.at(0).section(QLatin1Char('.'), 0, 0)},
                {QStringLiteral("id"), cols.at(0)},
                {QStringLiteral("version"), cols.at(1)},
                {QStringLiteral("repo"), cols.at(2)},
                {QStringLiteral("source"), QStringLiteral("DNF")}
            });
        }
    }
    return list;
}

QVariantList StoreBackend::parseFlatpakUpdates(const QString &output)
{
    QVariantList list;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() >= 2) {
            list.append(QVariantMap{
                {QStringLiteral("name"), cols.at(0).trimmed()},
                {QStringLiteral("id"), cols.at(1).trimmed()},
                {QStringLiteral("version"), cols.size() > 2 ? cols.at(2).trimmed() : QString()},
                {QStringLiteral("source"), QStringLiteral("Flatpak")}
            });
        }
    }
    return list;
}

QVariantList StoreBackend::parseSnapUpdates(const QString &output)
{
    QVariantList list;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (int i = 1; i < lines.size(); ++i) {
        const QStringList cols = lines.at(i).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (cols.size() >= 2) {
            list.append(QVariantMap{
                {QStringLiteral("name"), cols.at(0)},
                {QStringLiteral("id"), cols.at(0)},
                {QStringLiteral("version"), cols.at(1)},
                {QStringLiteral("source"), QStringLiteral("Snap")}
            });
        }
    }
    return list;
}

QVariantList StoreBackend::parseFlatpakSearch(const QString &output)
{
    QVariantList list;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() >= 3) {
            list.append(QVariantMap{
                {QStringLiteral("name"), cols.at(0).trimmed()},
                {QStringLiteral("description"), cols.at(1).trimmed()},
                {QStringLiteral("id"), cols.at(2).trimmed()},
                {QStringLiteral("source"), QStringLiteral("Flatpak")}
            });
            if (list.size() >= 20) break;
        }
    }
    return list;
}
