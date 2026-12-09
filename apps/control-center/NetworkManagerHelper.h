#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

/**
 * @brief NetworkManager connection profiles for the settings window: IP configuration (DHCP or fixed),
 *        DNS, VPN (OpenVPN and WireGuard), and Wi-Fi with a passphrase.
 *
 * Everything goes through `nmcli`, the interface NetworkManager documents for scripts, one asynchronous process
 * per request. Values are validated (NetworkConfig.h) before they are given to nmcli, which receives them as
 * separate arguments. Passphrases travel in a 0600 file, never on a command line.
 */
class NetworkManagerHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantList connections READ connections NOTIFY connectionsChanged)
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool messageIsError READ messageIsError NOTIFY messageChanged)
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit NetworkManagerHelper(QObject *parent = nullptr);

    QVariantList connections() const { return m_connections; }
    QVariantMap current() const { return m_current; }
    bool busy() const { return m_busy > 0; }
    QString message() const { return m_message; }
    bool messageIsError() const { return m_messageIsError; }
    bool available() const { return m_available; }

    Q_INVOKABLE void refresh();
    /// Closes the editor.
    Q_INVOKABLE void closeCurrent();
    /// Loads the editable settings of one profile into `current`.
    Q_INVOKABLE void load(const QString &uuid);
    /// Applies the form (see buildConnectionModifyArgs) to a profile and reconnects it when it is active.
    Q_INVOKABLE void applyIp(const QString &uuid, const QVariantMap &form);
    Q_INVOKABLE void activate(const QString &uuid);
    Q_INVOKABLE void deactivate(const QString &uuid);
    Q_INVOKABLE void remove(const QString &uuid);
    /// Imports an OpenVPN (.ovpn) or WireGuard (.conf) file as a connection.
    Q_INVOKABLE void importVpn(const QString &path);
    /// Connects to a protected Wi-Fi network with its passphrase.
    Q_INVOKABLE void connectWifi(const QString &ssid, const QString &passphrase);

Q_SIGNALS:
    void connectionsChanged();
    void currentChanged();
    void busyChanged();
    void messageChanged();

private:
    using Callback = std::function<void(int exitCode, const QString &out, const QString &err)>;
    void run(const QStringList &args, Callback done, const QByteArray &stdinData = {});
    void setMessage(const QString &text, bool isError);
    void beginBusy();
    void endBusy();

    QVariantList m_connections;
    QVariantMap m_current;
    QString m_message;
    bool m_messageIsError = false;
    int m_busy = 0;
    bool m_available = false;
};
