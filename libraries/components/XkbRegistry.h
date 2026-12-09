#pragma once

#include <QIODevice>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QXmlStreamReader>

/// Keyboard layouts known to xkb (rules/evdev.xml): a layout ("fr") or a variant of one ("fr(oss)").
struct XkbLayoutEntry
{
    QString id;     ///< "fr", "fr(oss)", "us(intl)"
    QString label;  ///< "French", "French (alt.)"
};

/// Reads the layouts and their variants from the xkb registry XML.
inline QList<XkbLayoutEntry> parseXkbRegistry(QIODevice *device)
{
    QList<XkbLayoutEntry> entries;
    QXmlStreamReader xml(device);
    bool inLayoutList = false;
    QString layoutName;
    bool inVariant = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            const QStringView tag = xml.name();
            if (tag == QLatin1String("layoutList")) {
                inLayoutList = true;
            } else if (inLayoutList && tag == QLatin1String("variant")) {
                inVariant = true;
            } else if (inLayoutList && tag == QLatin1String("configItem")) {
                QString name, description;
                while (!(xml.isEndElement() && xml.name() == QLatin1String("configItem")) && !xml.atEnd()) {
                    xml.readNext();
                    if (!xml.isStartElement()) continue;
                    if (xml.name() == QLatin1String("name")) name = xml.readElementText();
                    else if (xml.name() == QLatin1String("description")) description = xml.readElementText();
                }
                if (name.isEmpty()) continue;
                if (inVariant) {
                    if (!layoutName.isEmpty()) {
                        entries.append({layoutName + QLatin1Char('(') + name + QLatin1Char(')'), description});
                    }
                } else {
                    layoutName = name;
                    entries.append({name, description});
                }
            }
        } else if (xml.isEndElement()) {
            const QStringView tag = xml.name();
            if (tag == QLatin1String("layoutList")) inLayoutList = false;
            else if (tag == QLatin1String("variant")) inVariant = false;
            else if (tag == QLatin1String("layout")) layoutName.clear();
        }
    }
    return entries;
}

/// A layout id as it is written into kxkbrc: "fr", "us(intl)", "de(nodeadkeys)".
inline bool isValidXkbLayoutId(const QString &id)
{
    static const QRegularExpression re(QStringLiteral("^[a-z0-9_]{2,16}(\\([-a-z0-9_]{1,32}\\))?$"));
    return re.match(id).hasMatch();
}

/// The part before the variant: "fr(oss)" -> "fr".
inline QString xkbBaseLayout(const QString &id) { return id.section(QLatin1Char('('), 0, 0); }

/// Entries whose label or id contains the query, ignoring case and accents, best (shortest) matches first.
inline QList<XkbLayoutEntry> searchXkbLayouts(const QList<XkbLayoutEntry> &all, const QString &query, int limit)
{
    const auto plain = [](const QString &text) {
        return text.toLower().normalized(QString::NormalizationForm_D).remove(QRegularExpression(QStringLiteral("[\\x{0300}-\\x{036f}]")));
    };
    const QString q = plain(query.trimmed());
    QList<XkbLayoutEntry> found;
    if (q.isEmpty()) return found;
    for (const XkbLayoutEntry &entry : all) {
        if (plain(entry.label).contains(q) || plain(entry.id).contains(q)) found.append(entry);
    }
    std::stable_sort(found.begin(), found.end(), [](const XkbLayoutEntry &a, const XkbLayoutEntry &b) {
        return a.label.size() < b.label.size();
    });
    while (found.size() > limit) found.removeLast();
    return found;
}
