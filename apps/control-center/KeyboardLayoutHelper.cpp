#include "KeyboardLayoutHelper.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QFile>

#include <KConfig>
#include <KConfigGroup>

static const char kKeyboardService[] = "org.kde.keyboard";

KeyboardLayoutHelper::KeyboardLayoutHelper(QObject *parent)
    : QObject(parent)
{
    refresh();
}

void KeyboardLayoutHelper::setMessage(const QString &text)
{
    m_message = text;
    Q_EMIT messageChanged();
}

QStringList KeyboardLayoutHelper::configuredIds() const
{
    KConfig config(QStringLiteral("kxkbrc"));
    const QString list = config.group(QStringLiteral("Layout")).readEntry("LayoutList", QString());
    QStringList ids;
    for (const QString &token : list.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
        const QString id = token.trimmed();
        if (isValidXkbLayoutId(id)) ids.append(id);
    }
    return ids;
}

QString KeyboardLayoutHelper::labelFor(const QString &id)
{
    if (!m_registryLoaded) {
        // The registry is a large file: read once, when a label is first needed.
        QFile file(QStringLiteral("/usr/share/X11/xkb/rules/evdev.xml"));
        if (file.open(QIODevice::ReadOnly)) m_registry = parseXkbRegistry(&file);
        m_registryLoaded = true;
    }
    for (const XkbLayoutEntry &entry : std::as_const(m_registry)) {
        if (entry.id == id) return entry.label;
    }
    return id;
}

void KeyboardLayoutHelper::refresh()
{
    // The layouts and the active one come from KWin when it answers (it knows what is really loaded).
    QStringList ids;
    uint active = 0;
    QDBusMessage listCall = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKeyboardService), QStringLiteral("/Layouts"),
        QStringLiteral("org.kde.KeyboardLayouts"), QStringLiteral("getLayoutsList"));
    const QDBusMessage listReply = QDBusConnection::sessionBus().call(listCall, QDBus::Block, 1500);
    if (listReply.type() == QDBusMessage::ReplyMessage && !listReply.arguments().isEmpty()) {
        // a(sss): id, short name, long name
        const QDBusArgument arg = listReply.arguments().at(0).value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            QString id, shortName, longName;
            arg.beginStructure();
            arg >> id >> shortName >> longName;
            arg.endStructure();
            if (isValidXkbLayoutId(id)) ids.append(id);
        }
        arg.endArray();
    }
    if (ids.isEmpty()) ids = configuredIds();

    QDBusMessage activeCall = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKeyboardService), QStringLiteral("/Layouts"),
        QStringLiteral("org.kde.KeyboardLayouts"), QStringLiteral("getLayout"));
    const QDBusReply<uint> activeReply = QDBusConnection::sessionBus().call(activeCall, QDBus::Block, 1500);
    if (activeReply.isValid()) active = activeReply.value();

    QVariantList list;
    for (int i = 0; i < ids.size(); ++i) {
        list.append(QVariantMap{{QStringLiteral("index"), i}, {QStringLiteral("id"), ids.at(i)},
                                {QStringLiteral("label"), labelFor(ids.at(i))},
                                {QStringLiteral("active"), uint(i) == active}});
    }
    m_layouts = list;
    Q_EMIT layoutsChanged();
}

QVariantList KeyboardLayoutHelper::search(const QString &query)
{
    labelFor(QString()); // loads the registry
    QStringList used;
    for (const QVariant &l : std::as_const(m_layouts)) used.append(l.toMap().value(QStringLiteral("id")).toString());
    QVariantList results;
    for (const XkbLayoutEntry &entry : searchXkbLayouts(m_registry, query, 40)) {
        if (used.contains(entry.id)) continue;
        results.append(QVariantMap{{QStringLiteral("id"), entry.id}, {QStringLiteral("label"), entry.label}});
        if (results.size() >= 8) break;
    }
    return results;
}

void KeyboardLayoutHelper::activate(int index)
{
    if (index < 0 || index >= m_layouts.size()) return;
    QDBusMessage call = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKeyboardService), QStringLiteral("/Layouts"),
        QStringLiteral("org.kde.KeyboardLayouts"), QStringLiteral("setLayout"));
    call << uint(index);
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 1500);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        setMessage(tr("Le changement de disposition a échoué."));
        return;
    }
    setMessage(QString());
    refresh();
}

void KeyboardLayoutHelper::writeIds(const QStringList &ids)
{
    KConfig config(QStringLiteral("kxkbrc"));
    KConfigGroup group = config.group(QStringLiteral("Layout"));
    QStringList shortNames;
    for (const QString &id : ids) shortNames.append(xkbBaseLayout(id));
    group.writeEntry("Use", true, KConfigBase::Notify);
    group.writeEntry("LayoutList", ids.join(QLatin1Char(',')), KConfigBase::Notify);
    group.writeEntry("DisplayNames", shortNames.join(QLatin1Char(',')), KConfigBase::Notify);
    config.sync();
}

void KeyboardLayoutHelper::add(const QString &id)
{
    if (!canAdd()) { setMessage(tr("Quatre dispositions au plus.")); return; }
    if (!isValidXkbLayoutId(id)) return;
    // Only a layout the xkb registry knows: a wrong name leaves the session without a working keyboard.
    labelFor(QString());
    bool known = false;
    for (const XkbLayoutEntry &entry : std::as_const(m_registry)) {
        if (entry.id == id) { known = true; break; }
    }
    if (!known) { setMessage(tr("Disposition inconnue.")); return; }

    QStringList ids;
    for (const QVariant &l : std::as_const(m_layouts)) ids.append(l.toMap().value(QStringLiteral("id")).toString());
    if (ids.contains(id)) return;
    ids.append(id);
    writeIds(ids);
    setMessage(tr("Disposition ajoutée."));
    refresh();
}

void KeyboardLayoutHelper::remove(int index)
{
    if (index < 0 || index >= m_layouts.size()) return;
    if (m_layouts.size() <= 1) { setMessage(tr("Il faut garder au moins une disposition.")); return; }
    QStringList ids;
    for (int i = 0; i < m_layouts.size(); ++i) {
        if (i != index) ids.append(m_layouts.at(i).toMap().value(QStringLiteral("id")).toString());
    }
    writeIds(ids);
    setMessage(tr("Disposition retirée."));
    refresh();
}
