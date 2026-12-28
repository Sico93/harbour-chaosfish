// SPDX-License-Identifier: GPL-3.0-or-later
#include "schedulemodel.h"
#include "schedulerepository.h"

#include <sailfishapp.h>

#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    // Müssen zu [X-Sailjail] in harbour-chaosfish.desktop passen: bestimmen die Datenpfade.
    app->setOrganizationName(QStringLiteral("io.github.sico93"));
    app->setApplicationName(QStringLiteral("harbour-chaosfish"));
    app->setApplicationVersion(QStringLiteral(APP_VERSION));

    // Veranstaltungen kommen aus der Konfiguration, nicht aus dem Code (ADR-002).
    QJsonObject conference;
    QFile conf(SailfishApp::pathTo(QStringLiteral("conferences.json")).toLocalFile());
    if (conf.open(QIODevice::ReadOnly))
        conference = QJsonDocument::fromJson(conf.readAll()).array().first().toObject();

    ScheduleModel model;
    // Sailjail gibt nur ~/.config/<Org>/<App>/ frei, nicht die Standarddatei daneben.
    // Zwischenlösung bis zur setting-Tabelle in SQLite (Abschnitt 10 im Entwurf).
    QSettings settings(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
                           + QStringLiteral("/settings.ini"),
                       QSettings::IniFormat);
    model.setMode(settings.value(QStringLiteral("schedule_mode"), QStringLiteral("all")).toString());
    QObject::connect(&model, &ScheduleModel::modeChanged, [&settings, &model]() {
        settings.setValue(QStringLiteral("schedule_mode"), model.mode());
    });

    ScheduleRepository repository(&model, conference);

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty(QStringLiteral("scheduleModel"), &model);
    view->rootContext()->setContextProperty(QStringLiteral("scheduleRepository"), &repository);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    repository.loadCache();
    repository.refresh();
    return app->exec();
}
