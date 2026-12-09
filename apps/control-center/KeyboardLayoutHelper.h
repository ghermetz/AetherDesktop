#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include "XkbRegistry.h"

/**
 * @brief Keyboard layouts of the session: the layouts in use, the one active now, adding and removing.
 *
 * The list is kept in kxkbrc ([Layout] LayoutList, as KWin reads it); the active layout is switched live through
 * KWin's org.kde.keyboard D-Bus service. Layout ids are checked against the xkb registry before they are written.
 */
class KeyboardLayoutHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /// [{index, id, label, active}]
    Q_PROPERTY(QVariantList layouts READ layouts NOTIFY layoutsChanged)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY layoutsChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

public:
    explicit KeyboardLayoutHelper(QObject *parent = nullptr);

    QVariantList layouts() const { return m_layouts; }
    bool canAdd() const { return m_layouts.size() < 4; }
    QString message() const { return m_message; }

    Q_INVOKABLE void refresh();
    /// Layouts matching the typed text, as [{id, label}], at most 8 and none already in use.
    Q_INVOKABLE QVariantList search(const QString &query);
    Q_INVOKABLE void activate(int index);
    Q_INVOKABLE void add(const QString &id);
    Q_INVOKABLE void remove(int index);

Q_SIGNALS:
    void layoutsChanged();
    void messageChanged();

private:
    QStringList configuredIds() const;
    void writeIds(const QStringList &ids);
    QString labelFor(const QString &id);
    void setMessage(const QString &text);

    QVariantList m_layouts;
    QString m_message;
    QList<XkbLayoutEntry> m_registry;
    bool m_registryLoaded = false;
};
