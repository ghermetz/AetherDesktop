#pragma once

#include <QLocale>
#include <QString>

/**
 * @brief Priority of a .desktop key for the session language.
 *
 * Returns 2 for `base[lang_COUNTRY]`, 1 for `base[lang]`, 0 for anything else (including the
 * plain `base` key and other languages). The caller keeps the value with the highest rank, as
 * the Desktop Entry specification prescribes, instead of hard-coding one language.
 */
inline int desktopEntryLocaleRank(const QString &key, const QString &base)
{
    if (!key.startsWith(base) || key.size() <= base.size() + 2 || key.at(base.size()) != QLatin1Char('[')
        || !key.endsWith(QLatin1Char(']'))) {
        return 0;
    }
    const QString tag = key.mid(base.size() + 1, key.size() - base.size() - 2);
    const QString full = QLocale().name();               // fr_FR
    const QString lang = full.section(QLatin1Char('_'), 0, 0); // fr
    if (tag == full && full != lang) {
        return 2;
    }
    return tag == lang ? 1 : 0;
}
