#pragma once

#include <QFileInfo>
#include <QHostAddress>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>

/// Pure helpers behind the network page: what is accepted before a value is given to nmcli, and how nmcli's
/// terse output is read. The values reach nmcli as separate arguments (no shell), but nmcli writes them into
/// NetworkManager profiles that the whole system uses, so they are checked first.

/// Splits one line of `nmcli -t` output on ':' ; "\:" is a literal colon and "\\" a backslash.
inline QStringList splitNmcliTerse(const QString &line)
{
    QStringList fields;
    QString current;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('\\') && i + 1 < line.size()) {
            current.append(line.at(++i));
        } else if (c == QLatin1Char(':')) {
            fields.append(current);
            current.clear();
        } else {
            current.append(c);
        }
    }
    fields.append(current);
    return fields;
}

inline bool isNmUuid(const QString &text)
{
    static const QRegularExpression re(
        QStringLiteral("^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$"));
    return re.match(text).hasMatch();
}

inline bool isValidIpv4(const QString &text)
{
    static const QRegularExpression dotted(QStringLiteral("^[0-9]{1,3}(\\.[0-9]{1,3}){3}$"));
    QHostAddress address;
    return dotted.match(text).hasMatch() && address.setAddress(text) && address.protocol() == QAbstractSocket::IPv4Protocol;
}

inline bool isValidIpAddress(const QString &text)
{
    QHostAddress address;
    return !text.contains(QLatin1Char('%')) && address.setAddress(text)
        && (address.protocol() == QAbstractSocket::IPv4Protocol || address.protocol() == QAbstractSocket::IPv6Protocol);
}

/// "1.1.1.1, 8.8.8.8" or "1.1.1.1 8.8.8.8" -> the addresses; `ok` is false when one of them is not an IP address.
inline QStringList parseDnsServers(const QString &text, bool *ok)
{
    QStringList servers;
    const QStringList parts = text.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        if (!isValidIpAddress(part)) {
            *ok = false;
            return {};
        }
        servers.append(part);
    }
    *ok = servers.size() <= 3;
    return *ok ? servers : QStringList();
}

/// The settings of an IPv4 connection as the form gives them -> the arguments of `nmcli connection modify`.
/// Empty with `error` set when the form is not acceptable.
///   method4: "auto" or "manual"; address, prefix, gateway: for "manual"; dns: free text; ignoreAutoDns: bool;
///   method6: "auto" or "disabled"; autoconnect: bool
inline QStringList buildConnectionModifyArgs(const QVariantMap &form, QString *error)
{
    QStringList args;
    const QString method4 = form.value(QStringLiteral("method4")).toString();
    if (method4 == QStringLiteral("manual")) {
        const QString address = form.value(QStringLiteral("address")).toString().trimmed();
        const int prefix = form.value(QStringLiteral("prefix")).toInt();
        const QString gateway = form.value(QStringLiteral("gateway")).toString().trimmed();
        if (!isValidIpv4(address)) { *error = QStringLiteral("Adresse IPv4 invalide."); return {}; }
        if (prefix < 1 || prefix > 32) { *error = QStringLiteral("Le préfixe doit être compris entre 1 et 32."); return {}; }
        if (!gateway.isEmpty() && !isValidIpv4(gateway)) { *error = QStringLiteral("Passerelle invalide."); return {}; }
        args << QStringLiteral("ipv4.method") << QStringLiteral("manual")
             << QStringLiteral("ipv4.addresses") << QStringLiteral("%1/%2").arg(address).arg(prefix)
             << QStringLiteral("ipv4.gateway") << gateway;
    } else if (method4 == QStringLiteral("auto")) {
        args << QStringLiteral("ipv4.method") << QStringLiteral("auto")
             << QStringLiteral("ipv4.addresses") << QString()
             << QStringLiteral("ipv4.gateway") << QString();
    } else {
        *error = QStringLiteral("Méthode IPv4 inconnue.");
        return {};
    }

    bool dnsOk = true;
    const QStringList dns = parseDnsServers(form.value(QStringLiteral("dns")).toString(), &dnsOk);
    if (!dnsOk) { *error = QStringLiteral("Serveurs DNS invalides (3 adresses IP au plus)."); return {}; }
    // Only IPv4 servers go to ipv4.dns, the others to ipv6.dns.
    QStringList dns4, dns6;
    for (const QString &server : dns) (isValidIpv4(server) ? dns4 : dns6).append(server);
    args << QStringLiteral("ipv4.dns") << dns4.join(QLatin1Char(' '))
         << QStringLiteral("ipv4.ignore-auto-dns") << (form.value(QStringLiteral("ignoreAutoDns")).toBool() ? QStringLiteral("yes") : QStringLiteral("no"))
         << QStringLiteral("ipv6.dns") << dns6.join(QLatin1Char(' '));

    const QString method6 = form.value(QStringLiteral("method6")).toString();
    if (method6 == QStringLiteral("auto") || method6 == QStringLiteral("disabled")) {
        args << QStringLiteral("ipv6.method") << method6;
    } else if (!method6.isEmpty()) {
        *error = QStringLiteral("Méthode IPv6 inconnue.");
        return {};
    }
    args << QStringLiteral("connection.autoconnect")
         << (form.value(QStringLiteral("autoconnect"), true).toBool() ? QStringLiteral("yes") : QStringLiteral("no"));
    return args;
}

/// A WPA passphrase is 8 to 63 characters, or 64 hexadecimal digits.
inline bool isValidWpaPassphrase(const QString &passphrase)
{
    static const QRegularExpression hex(QStringLiteral("^[0-9a-fA-F]{64}$"));
    return (passphrase.size() >= 8 && passphrase.size() <= 63) || hex.match(passphrase).hasMatch();
}

/// What the profile list calls a connection: ethernet, wifi, vpn, wireguard or other.
inline QString connectionKind(const QString &nmType)
{
    if (nmType == QStringLiteral("802-3-ethernet") || nmType == QStringLiteral("ethernet")) return QStringLiteral("ethernet");
    if (nmType == QStringLiteral("802-11-wireless") || nmType == QStringLiteral("wifi")) return QStringLiteral("wifi");
    if (nmType == QStringLiteral("vpn")) return QStringLiteral("vpn");
    if (nmType == QStringLiteral("wireguard")) return QStringLiteral("wireguard");
    return QStringLiteral("other");
}

/// A VPN configuration file the user picked: a regular file ending in .ovpn or .conf, of a sane size.
inline bool isImportableVpnFile(const QString &path)
{
    const QFileInfo info(path);
    const QString suffix = info.suffix().toLower();
    return info.isFile() && info.size() > 0 && info.size() < 1024 * 1024
        && (suffix == QStringLiteral("ovpn") || suffix == QStringLiteral("conf"));
}

/// "wireguard" for a .conf file, "openvpn" for .ovpn: the type nmcli's import expects.
inline QString vpnImportType(const QString &path)
{
    return QFileInfo(path).suffix().toLower() == QStringLiteral("ovpn") ? QStringLiteral("openvpn") : QStringLiteral("wireguard");
}

/// Wi-Fi scan results: the same network seen by several access points is listed once (its strongest signal),
/// the connected one first, then by signal. Each entry holds {ssid, signal, active, security}.
inline QVariantList collapseWifiNetworks(const QVariantList &raw, int limit)
{
    QVariantList merged;
    for (const QVariant &entry : raw) {
        const QVariantMap network = entry.toMap();
        bool found = false;
        for (QVariant &existing : merged) {
            QVariantMap map = existing.toMap();
            if (map.value(QStringLiteral("ssid")) != network.value(QStringLiteral("ssid"))) continue;
            if (network.value(QStringLiteral("signal")).toInt() > map.value(QStringLiteral("signal")).toInt()) {
                map[QStringLiteral("signal")] = network.value(QStringLiteral("signal"));
                map[QStringLiteral("security")] = network.value(QStringLiteral("security"));
            }
            if (network.value(QStringLiteral("active")).toBool()) map[QStringLiteral("active")] = true;
            existing = map;
            found = true;
            break;
        }
        if (!found) merged.append(network);
    }
    std::stable_sort(merged.begin(), merged.end(), [](const QVariant &a, const QVariant &b) {
        const QVariantMap x = a.toMap(), y = b.toMap();
        if (x.value(QStringLiteral("active")).toBool() != y.value(QStringLiteral("active")).toBool())
            return x.value(QStringLiteral("active")).toBool();
        return x.value(QStringLiteral("signal")).toInt() > y.value(QStringLiteral("signal")).toInt();
    });
    while (merged.size() > limit) merged.removeLast();
    return merged;
}
