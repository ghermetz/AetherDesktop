#include "NetworkManagerHelper.h"
#include "NetworkConfig.h"

#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTimer>

NetworkManagerHelper::NetworkManagerHelper(QObject *parent)
    : QObject(parent)
    , m_available(!QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty())
{
    if (m_available) {
        refresh();
    }
}

void NetworkManagerHelper::beginBusy()
{
    if (m_busy++ == 0) Q_EMIT busyChanged();
}

void NetworkManagerHelper::endBusy()
{
    if (--m_busy == 0) Q_EMIT busyChanged();
}

void NetworkManagerHelper::setMessage(const QString &text, bool isError)
{
    m_message = text;
    m_messageIsError = isError;
    Q_EMIT messageChanged();
}

// One nmcli process per request, ended after 40 s: a connection that never comes up must not hold the page.
void NetworkManagerHelper::run(const QStringList &args, Callback done, const QByteArray &stdinData)
{
    const QString nmcli = QStandardPaths::findExecutable(QStringLiteral("nmcli"));
    if (nmcli.isEmpty()) {
        setMessage(tr("NetworkManager (nmcli) est introuvable."), true);
        return;
    }
    auto *proc = new QProcess(this);
    beginBusy();
    connect(proc, &QProcess::errorOccurred, this, [this, proc, done](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            proc->deleteLater();
            endBusy();
            done(-1, QString(), tr("nmcli n'a pas pu démarrer."));
        }
    });
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, proc, done](int exitCode, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        endBusy();
        done(exitCode, out, err);
    });
    QTimer::singleShot(40 * 1000, proc, [proc]() {
        if (proc->state() != QProcess::NotRunning) proc->kill();
    });
    proc->start(nmcli, args);
    if (!stdinData.isEmpty()) {
        proc->write(stdinData);
    }
    proc->closeWriteChannel();
}

void NetworkManagerHelper::refresh()
{
    run({QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("NAME,UUID,TYPE,DEVICE,ACTIVE"),
         QStringLiteral("connection"), QStringLiteral("show")},
        [this](int code, const QString &out, const QString &err) {
            if (code != 0) {
                setMessage(err.isEmpty() ? tr("Lecture des connexions impossible.") : err, true);
                return;
            }
            QVariantList list;
            for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
                const QStringList f = splitNmcliTerse(line);
                if (f.size() < 5 || !isNmUuid(f.at(1))) continue;
                const QString kind = connectionKind(f.at(2));
                // Loopback, bridges and the like are not something the user configures here.
                if (kind == QStringLiteral("other")) continue;
                list.append(QVariantMap{
                    {QStringLiteral("name"), f.at(0)},
                    {QStringLiteral("uuid"), f.at(1)},
                    {QStringLiteral("kind"), kind},
                    {QStringLiteral("device"), f.at(3)},
                    {QStringLiteral("active"), f.at(4) == QStringLiteral("yes")}
                });
            }
            m_connections = list;
            Q_EMIT connectionsChanged();
        });
}

void NetworkManagerHelper::closeCurrent()
{
    m_current.clear();
    Q_EMIT currentChanged();
}

void NetworkManagerHelper::load(const QString &uuid)
{
    if (!isNmUuid(uuid)) return;
    run({QStringLiteral("-t"), QStringLiteral("-f"),
         QStringLiteral("connection.id,connection.type,connection.autoconnect,ipv4.method,ipv4.addresses,ipv4.gateway,"
                        "ipv4.dns,ipv4.ignore-auto-dns,ipv6.method,IP4.ADDRESS,IP4.GATEWAY,IP4.DNS"),
         QStringLiteral("connection"), QStringLiteral("show"), uuid},
        [this, uuid](int code, const QString &out, const QString &err) {
            if (code != 0) {
                setMessage(err.isEmpty() ? tr("Lecture de la connexion impossible.") : err, true);
                return;
            }
            // "field:value": the value may hold colons (IPv6), only the first one separates.
            QVariantMap raw;
            for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
                const int sep = line.indexOf(QLatin1Char(':'));
                if (sep <= 0) continue;
                const QString key = line.left(sep);
                const QString value = line.mid(sep + 1);
                // IP4.ADDRESS[1], IP4.DNS[1]… keep the first one of each.
                const QString base = key.section(QLatin1Char('['), 0, 0);
                if (!raw.contains(base)) raw.insert(base, value);
            }
            const QString address = raw.value(QStringLiteral("ipv4.addresses")).toString().section(QLatin1Char(','), 0, 0).trimmed();
            QString ipOnly = address.section(QLatin1Char('/'), 0, 0);
            int prefix = address.section(QLatin1Char('/'), 1, 1).toInt();
            if (ipOnly.isEmpty()) prefix = 24;
            QString dns = raw.value(QStringLiteral("ipv4.dns")).toString();
            dns.replace(QLatin1Char(','), QLatin1Char(' '));
            m_current = QVariantMap{
                {QStringLiteral("uuid"), uuid},
                {QStringLiteral("name"), raw.value(QStringLiteral("connection.id")).toString()},
                {QStringLiteral("kind"), connectionKind(raw.value(QStringLiteral("connection.type")).toString())},
                {QStringLiteral("autoconnect"), raw.value(QStringLiteral("connection.autoconnect")).toString() != QStringLiteral("no")},
                {QStringLiteral("method4"), raw.value(QStringLiteral("ipv4.method")).toString() == QStringLiteral("manual")
                                                ? QStringLiteral("manual") : QStringLiteral("auto")},
                {QStringLiteral("address"), ipOnly},
                {QStringLiteral("prefix"), prefix > 0 ? prefix : 24},
                {QStringLiteral("gateway"), raw.value(QStringLiteral("ipv4.gateway")).toString()},
                {QStringLiteral("dns"), dns.trimmed()},
                {QStringLiteral("ignoreAutoDns"), raw.value(QStringLiteral("ipv4.ignore-auto-dns")).toString() == QStringLiteral("yes")},
                {QStringLiteral("method6"), raw.value(QStringLiteral("ipv6.method")).toString() == QStringLiteral("disabled")
                                                ? QStringLiteral("disabled") : QStringLiteral("auto")},
                // What the connection really got, when it is up.
                {QStringLiteral("liveAddress"), raw.value(QStringLiteral("IP4.ADDRESS")).toString()},
                {QStringLiteral("liveGateway"), raw.value(QStringLiteral("IP4.GATEWAY")).toString()},
                {QStringLiteral("liveDns"), raw.value(QStringLiteral("IP4.DNS")).toString()}
            };
            Q_EMIT currentChanged();
        });
}

void NetworkManagerHelper::applyIp(const QString &uuid, const QVariantMap &form)
{
    if (!isNmUuid(uuid)) return;
    QString error;
    const QStringList settings = buildConnectionModifyArgs(form, &error);
    if (settings.isEmpty()) {
        setMessage(tr("%1").arg(error), true);
        return;
    }
    QStringList args{QStringLiteral("connection"), QStringLiteral("modify"), uuid};
    args.append(settings);
    run(args, [this, uuid](int code, const QString &, const QString &err) {
        if (code != 0) {
            setMessage(err.isEmpty() ? tr("La modification a échoué.") : err, true);
            return;
        }
        // A saved profile only takes effect when it is brought up again.
        const bool wasActive = [&]() {
            for (const QVariant &c : std::as_const(m_connections)) {
                const QVariantMap m = c.toMap();
                if (m.value(QStringLiteral("uuid")).toString() == uuid) return m.value(QStringLiteral("active")).toBool();
            }
            return false;
        }();
        if (!wasActive) {
            setMessage(tr("Réglages enregistrés. Ils s'appliqueront à la prochaine connexion."), false);
            load(uuid);
            return;
        }
        run({QStringLiteral("connection"), QStringLiteral("up"), uuid},
            [this, uuid](int upCode, const QString &, const QString &upErr) {
                setMessage(upCode == 0 ? tr("Réglages appliqués.")
                                       : (upErr.isEmpty() ? tr("Réglages enregistrés, mais la reconnexion a échoué.") : upErr),
                           upCode != 0);
                refresh();
                load(uuid);
            });
    });
}

void NetworkManagerHelper::activate(const QString &uuid)
{
    if (!isNmUuid(uuid)) return;
    run({QStringLiteral("connection"), QStringLiteral("up"), uuid},
        [this](int code, const QString &, const QString &err) {
            setMessage(code == 0 ? tr("Connexion établie.") : (err.isEmpty() ? tr("La connexion a échoué.") : err), code != 0);
            refresh();
        });
}

void NetworkManagerHelper::deactivate(const QString &uuid)
{
    if (!isNmUuid(uuid)) return;
    run({QStringLiteral("connection"), QStringLiteral("down"), uuid},
        [this](int code, const QString &, const QString &err) {
            setMessage(code == 0 ? tr("Connexion arrêtée.") : (err.isEmpty() ? tr("L'arrêt a échoué.") : err), code != 0);
            refresh();
        });
}

void NetworkManagerHelper::remove(const QString &uuid)
{
    if (!isNmUuid(uuid)) return;
    run({QStringLiteral("connection"), QStringLiteral("delete"), uuid},
        [this, uuid](int code, const QString &, const QString &err) {
            setMessage(code == 0 ? tr("Connexion supprimée.") : (err.isEmpty() ? tr("La suppression a échoué.") : err), code != 0);
            if (code == 0 && m_current.value(QStringLiteral("uuid")).toString() == uuid) {
                m_current.clear();
                Q_EMIT currentChanged();
            }
            refresh();
        });
}

void NetworkManagerHelper::importVpn(const QString &path)
{
    if (!isImportableVpnFile(path)) {
        setMessage(tr("Choisissez un fichier .ovpn (OpenVPN) ou .conf (WireGuard)."), true);
        return;
    }
    run({QStringLiteral("connection"), QStringLiteral("import"), QStringLiteral("type"), vpnImportType(path),
         QStringLiteral("file"), path},
        [this](int code, const QString &, const QString &err) {
            setMessage(code == 0 ? tr("VPN importé.") : (err.isEmpty() ? tr("L'import a échoué.") : err), code != 0);
            refresh();
        });
}

void NetworkManagerHelper::connectWifi(const QString &ssid, const QString &passphrase)
{
    const QString name = ssid.trimmed();
    if (name.isEmpty() || name.size() > 32) {
        setMessage(tr("Nom de réseau invalide."), true);
        return;
    }
    if (!isValidWpaPassphrase(passphrase)) {
        setMessage(tr("La phrase secrète WPA compte de 8 à 63 caractères."), true);
        return;
    }
    // The passphrase goes in a private file read by nmcli, not on the command line where every process of the
    // machine can read it.
    auto *file = new QTemporaryFile(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)
                                    + QStringLiteral("/aether-wifi-XXXXXX"), this);
    if (!file->open()) {
        file->deleteLater();
        setMessage(tr("Impossible de préparer la connexion."), true);
        return;
    }
    file->setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file->write(QByteArrayLiteral("802-11-wireless-security.psk:") + passphrase.toUtf8() + '\n');
    file->flush();
    const QString passFile = file->fileName();

    run({QStringLiteral("connection"), QStringLiteral("add"), QStringLiteral("type"), QStringLiteral("wifi"),
         QStringLiteral("con-name"), name, QStringLiteral("ssid"), name,
         QStringLiteral("wifi-sec.key-mgmt"), QStringLiteral("wpa-psk")},
        [this, name, passFile, file](int code, const QString &out, const QString &err) {
            if (code != 0) {
                file->deleteLater();
                setMessage(err.isEmpty() ? tr("Création du profil impossible.") : err, true);
                return;
            }
            // "Connection 'x' (uuid) successfully added." : the uuid is the last parenthesised group.
            const int open = out.lastIndexOf(QLatin1Char('('));
            const QString uuid = open >= 0 ? out.mid(open + 1, 36) : QString();
            if (!isNmUuid(uuid)) {
                file->deleteLater();
                setMessage(tr("Profil créé, mais sa connexion n'a pas pu être lancée."), true);
                refresh();
                return;
            }
            run({QStringLiteral("connection"), QStringLiteral("up"), uuid, QStringLiteral("passwd-file"), passFile},
                [this, name, file, uuid](int upCode, const QString &, const QString &upErr) {
                    file->deleteLater(); // removes the private file
                    if (upCode != 0) {
                        // Do not leave a profile that cannot connect.
                        run({QStringLiteral("connection"), QStringLiteral("delete"), uuid},
                            [this](int, const QString &, const QString &) { refresh(); });
                    }
                    setMessage(upCode == 0 ? tr("Connecté à %1.").arg(name)
                                           : (upErr.isEmpty() ? tr("Connexion à %1 impossible (phrase secrète ?).").arg(name) : upErr),
                               upCode != 0);
                    refresh();
                });
        });
}
