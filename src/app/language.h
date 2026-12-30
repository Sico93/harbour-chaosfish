// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QStringList>
#include <QTranslator>

// Sprache der Oberfläche (ADR-016). Quelltexte sind Englisch; Übersetzungen liegen als
// harbour-chaosfish-<code>.qm in /usr/share/harbour-chaosfish/i18n. Bewusst nicht im Ordner
// „translations“: den lädt libsailfishapp sonst selbst nach Systemsprache, und eine
// Einstellung „English“ fiele für alles ohne Eintrag auf diese Übersetzung zurück.
// Qt 5.6 kennt kein QQmlEngine::retranslate(), deshalb gilt ein Wechsel ab dem nächsten Start.
namespace Language {

inline QString fileName(const QString &code)
{
    return QStringLiteral("harbour-chaosfish-") + code + QStringLiteral(".qm");
}

// Codes aller installierten Übersetzungen plus "en" (Quellsprache), sortiert
inline QStringList available(const QString &dir)
{
    QStringList codes;
    codes << QStringLiteral("en");
    const QStringList files = QDir(dir).entryList(QStringList() << QStringLiteral("harbour-chaosfish-*.qm"), QDir::Files);
    for (const QString &f : files) {
        const QString code = f.mid(18, f.size() - 18 - 3); // "harbour-chaosfish-" … ".qm"
        if (!code.isEmpty() && !codes.contains(code))
            codes << code;
    }
    codes.sort();
    return codes;
}

// Gewählte Einstellung ("" = Systemsprache) auf einen verfügbaren Code abbilden
inline QString resolve(const QString &setting, const QStringList &codes)
{
    if (!setting.isEmpty() && codes.contains(setting))
        return setting;
    // Systemsprache: erst genau (pt_BR), dann nur die Sprache (pt), sonst Englisch
    for (const QString &ui : QLocale::system().uiLanguages()) {
        QString code = ui;
        code.replace(QLatin1Char('-'), QLatin1Char('_'));
        if (codes.contains(code))
            return code;
        code = code.section(QLatin1Char('_'), 0, 0);
        if (codes.contains(code))
            return code;
    }
    return QStringLiteral("en");
}

// Übersetzung laden und, wenn ausdrücklich gewählt, auch Datums- und Zahlenformate umstellen
inline QString install(QCoreApplication *app, const QString &setting, const QString &dir)
{
    const QString code = resolve(setting, available(dir));
    QTranslator *translator = new QTranslator(app);
    if (translator->load(fileName(code), dir))
        app->installTranslator(translator);
    else
        delete translator;
    if (!setting.isEmpty())
        QLocale::setDefault(QLocale(code));
    return code;
}

} // namespace Language
