// SPDX-License-Identifier: GPL-3.0-or-later
#include "backupservice.h"
#include "bookmarkstore.h"
#include "clock.h"
#include "downloadservice.h"
#include "nowplaying.h"
#include "livestreammodel.h"
#include "livestreamrepository.h"
#include "networkfactory.h"
#include "reminderservice.h"
#include "recordingrepository.h"
#include "schedulemodel.h"
#include "recordinglistmodel.h"
#include "schedulerepository.h"
#include "uisettings.h"
#include "listselection.h"

#include <sailfishapp.h>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QScopedPointer>
#include <QSettings>
#include <QStandardPaths>

Q_DECL_EXPORT int main(int argc, char *argv[]) // Export für den Booster (Harbour-Validator)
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

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString cacheDir = dataDir + QLatin1Char('/') + conference.value(QStringLiteral("id")).toString();
    QDir().mkpath(cacheDir);

    ScheduleModel scheduleModel;
    ScheduleModel watchlistModel(true);
    // Ansicht einer einzelnen Liste (ADR-015), gleiche Bereiche wie die Watchlist
    ScheduleModel listModel(true);
    // Seite „Aufzeichnungen“: ungefilterter Fahrplan, davor Filter und Sortierung nach Klickzahl
    ScheduleModel recordedSource;
    RecordingListModel recordingListModel;
    recordingListModel.setSourceModel(&recordedSource);
    LivestreamModel livestreamModel;

    // Sailjail gibt nur ~/.config/<Org>/<App>/ frei, nicht die Standarddatei daneben.
    // Zwischenlösung bis zur setting-Tabelle in SQLite (Abschnitt 10 im Entwurf).
    QSettings settings(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
                           + QStringLiteral("/settings.ini"),
                       QSettings::IniFormat);
    scheduleModel.setMode(settings.value(QStringLiteral("schedule_mode"), QStringLiteral("all")).toString());
    scheduleModel.setHideUnknown(settings.value(QStringLiteral("hide_unknown_remote"), false).toBool());
    QObject::connect(&scheduleModel, &ScheduleModel::modeChanged, [&settings, &scheduleModel]() {
        settings.setValue(QStringLiteral("schedule_mode"), scheduleModel.mode());
    });
    QObject::connect(&scheduleModel, &ScheduleModel::hideUnknownChanged, [&settings, &scheduleModel]() {
        settings.setValue(QStringLiteral("hide_unknown_remote"), scheduleModel.hideUnknown());
    });
    recordingListModel.setSortOrder(settings.value(QStringLiteral("recordings_sort"), QStringLiteral("views")).toString());
    QObject::connect(&recordingListModel, &RecordingListModel::sortOrderChanged, [&settings, &recordingListModel]() {
        settings.setValue(QStringLiteral("recordings_sort"), recordingListModel.sortOrder());
    });
    scheduleModel.setHiddenTracks(settings.value(QStringLiteral("hidden_tracks")).toStringList());
    QObject::connect(&scheduleModel, &ScheduleModel::hiddenTracksChanged, [&settings, &scheduleModel]() {
        settings.setValue(QStringLiteral("hidden_tracks"), scheduleModel.hiddenTracks());
    });

    // Sprache vor allem anderen, was Texte erzeugt (Standardliste in BookmarkStore, QML) (ADR-016)
    const QString i18nDir = SailfishApp::pathTo(QStringLiteral("i18n")).toLocalFile();
    const QString activeLanguage = Language::install(app.data(), UiSettings::languageSetting(&settings), i18nDir);
    UiSettings uiSettings(&settings, i18nDir, activeLanguage);

    BookmarkStore bookmarks;
    if (!bookmarks.open(dataDir + QStringLiteral("/chaosfish.sqlite")))
        qWarning() << "Datenbank nicht verfügbar:" << bookmarks.lastError();
    scheduleModel.setMarkedGuids(bookmarks.all());
    watchlistModel.setMarkedGuids(bookmarks.all());
    recordedSource.setMarkedGuids(bookmarks.all());
    livestreamModel.setMarkedGuids(bookmarks.all());
    // Abspielfortschritt (ADR-005)
    bookmarks.setWatchedThreshold(settings.value(QStringLiteral("watched_threshold"), Progress::DefaultThreshold).toDouble());
    QObject::connect(&bookmarks, &BookmarkStore::watchedThresholdChanged, [&settings, &bookmarks]() {
        settings.setValue(QStringLiteral("watched_threshold"), bookmarks.watchedThreshold());
    });
    for (ScheduleModel *m : { &scheduleModel, &watchlistModel, &listModel, &recordedSource })
        m->setWatchedThreshold(bookmarks.watchedThreshold());
    QObject::connect(&bookmarks, &BookmarkStore::watchedThresholdChanged,
                     [&bookmarks, &scheduleModel, &watchlistModel, &listModel, &recordedSource]() {
        for (ScheduleModel *m : { &scheduleModel, &watchlistModel, &listModel, &recordedSource })
            m->setWatchedThreshold(bookmarks.watchedThreshold());
    });
    scheduleModel.setProgress(bookmarks.progressAll());
    watchlistModel.setProgress(bookmarks.progressAll());
    listModel.setProgress(bookmarks.progressAll());
    ListSelection listSelection(&bookmarks, &listModel);
    recordedSource.setProgress(bookmarks.progressAll());
    QObject::connect(&bookmarks, &BookmarkStore::progressChanged, &scheduleModel, &ScheduleModel::updateProgress);
    QObject::connect(&bookmarks, &BookmarkStore::progressChanged, &watchlistModel, &ScheduleModel::updateProgress);
    QObject::connect(&bookmarks, &BookmarkStore::progressChanged, &listModel, &ScheduleModel::updateProgress);
    QObject::connect(&bookmarks, &BookmarkStore::progressChanged, &recordedSource, &ScheduleModel::updateProgress);
    QObject::connect(&bookmarks, &BookmarkStore::markedChanged, &livestreamModel, &LivestreamModel::setMarked);
    QObject::connect(&bookmarks, &BookmarkStore::markedChanged, &scheduleModel, &ScheduleModel::setMarked);
    QObject::connect(&bookmarks, &BookmarkStore::markedChanged, &watchlistModel, &ScheduleModel::setMarked);
    QObject::connect(&bookmarks, &BookmarkStore::markedChanged, &recordedSource, &ScheduleModel::setMarked);
    // Beim Markieren den aktuellen Stand festhalten: Vergleichsbasis für spätere Änderungsmeldungen (ADR-008).
    // Absichtlich nicht bei jedem Abruf aktualisieren, sonst gingen Änderungen unbemerkt verloren.
    QObject::connect(&bookmarks, &BookmarkStore::markedChanged, [&bookmarks, &scheduleModel](const QString &guid, bool marked) {
        if (!marked)
            return;
        const Session *s = scheduleModel.sessionByGuid(guid);
        if (!s)
            return;
        BookmarkStore::Seen seen;
        seen.title = s->title;
        seen.roomGuid = s->roomGuid;
        seen.startUtc = s->startUtc;
        seen.state = s->state;
        bookmarks.updateSeen(guid, seen);
    });

    QNetworkAccessManager nam;
    ScheduleRepository scheduleRepository(&nam, cacheDir, conference);
    RecordingRepository recordingRepository(&nam, cacheDir, conference);
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &scheduleModel, &ScheduleModel::setSchedule);
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &watchlistModel, &ScheduleModel::setSchedule);
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &listModel, &ScheduleModel::setSchedule);
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &recordedSource, &ScheduleModel::setSchedule);
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &livestreamModel, &LivestreamModel::setSchedule);
    LivestreamRepository livestreamRepository(&nam, cacheDir, conference);

    ReminderService reminders(&bookmarks, &scheduleModel);
    reminders.setRemindersEnabled(settings.value(QStringLiteral("reminders_enabled"), true).toBool());
    reminders.setChangesEnabled(settings.value(QStringLiteral("change_notices_enabled"), true).toBool());
    reminders.setLeadMinutes(settings.value(QStringLiteral("reminder_lead_minutes"), 10).toInt());
    QObject::connect(&reminders, &ReminderService::settingsChanged, [&settings, &reminders]() {
        settings.setValue(QStringLiteral("reminders_enabled"), reminders.remindersEnabled());
        settings.setValue(QStringLiteral("change_notices_enabled"), reminders.changesEnabled());
        settings.setValue(QStringLiteral("reminder_lead_minutes"), reminders.leadMinutes());
    });
    QObject::connect(&scheduleRepository, &ScheduleRepository::scheduleReady, &reminders, &ReminderService::setSchedule);
    QObject::connect(&reminders, &ReminderService::ghostsChanged, &watchlistModel, &ScheduleModel::setGhosts);
    QObject::connect(&reminders, &ReminderService::ghostsChanged, &listModel, &ScheduleModel::setGhosts);
    QObject::connect(&reminders, &ReminderService::refreshWanted, &scheduleRepository, &ScheduleRepository::refresh);
    QObject::connect(&livestreamRepository, &LivestreamRepository::conferenceReady, &livestreamModel, &LivestreamModel::setConference);
    QObject::connect(&recordingRepository, &RecordingRepository::recordingsReady, &scheduleModel, &ScheduleModel::setRecordings);
    QObject::connect(&recordingRepository, &RecordingRepository::recordingsReady, &watchlistModel, &ScheduleModel::setRecordings);
    QObject::connect(&recordingRepository, &RecordingRepository::recordingsReady, &listModel, &ScheduleModel::setRecordings);
    QObject::connect(&recordingRepository, &RecordingRepository::viewCountsReady, &recordedSource, &ScheduleModel::setViewCounts);
    QObject::connect(&recordingRepository, &RecordingRepository::recordingsReady, &recordedSource, &ScheduleModel::setRecordings);
    // Mit dem Fahrplan wird auch der Stand der Aufzeichnungen aktualisiert (ADR-009).
    QObject::connect(&scheduleRepository, &ScheduleRepository::refreshStarted, &recordingRepository, &RecordingRepository::refresh);

    // Vor der View anlegen: Sie wird zuerst zerstört und braucht beide bis zuletzt.
    Clock clock;
    // Watchlist-Bereiche „Läuft jetzt“/„Demnächst“ folgen der Uhr (ADR-004)
    watchlistModel.setNow(clock.now());
    listModel.setNow(clock.now());
    QObject::connect(&clock, &Clock::tick, [&clock, &watchlistModel, &listModel]() {
        watchlistModel.setNow(clock.now());
        listModel.setNow(clock.now());
    });
    NowPlaying nowPlaying;
    // Wunschsprache der Aufzeichnungen (ADR-012), leer = Original
    recordingRepository.setPreferredLanguage(settings.value(QStringLiteral("recording_language")).toString());
    QObject::connect(&recordingRepository, &RecordingRepository::preferredLanguageChanged, [&settings, &recordingRepository]() {
        settings.setValue(QStringLiteral("recording_language"), recordingRepository.preferredLanguage());
    });
    // Downloads privat in der App (ADR-013)
    DownloadService downloads(&nam, dataDir + QStringLiteral("/downloads"), &recordingRepository);
    downloads.setQuality(settings.value(QStringLiteral("download_quality"), QStringLiteral("hd")).toString());
    QObject::connect(&downloads, &DownloadService::qualityChanged, [&settings, &downloads]() {
        settings.setValue(QStringLiteral("download_quality"), downloads.quality());
    });
    // Sicherung nach ~/Documents (ADR-010)
    BackupService backupService(&bookmarks, &scheduleModel, dataDir, conference.value(QStringLiteral("id")).toString());
    QObject::connect(&backupService, &BackupService::imported, &reminders, &ReminderService::recheck);
    ChaosfishNetworkFactory networkFactory;
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);
    QQmlContext *ctx = view->rootContext();
    ctx->setContextProperty(QStringLiteral("scheduleModel"), &scheduleModel);
    ctx->setContextProperty(QStringLiteral("uiSettings"), &uiSettings);
    ctx->setContextProperty(QStringLiteral("watchlistModel"), &watchlistModel);
    ctx->setContextProperty(QStringLiteral("listModel"), &listModel);
    ctx->setContextProperty(QStringLiteral("listSelection"), &listSelection);
    ctx->setContextProperty(QStringLiteral("recordingListModel"), &recordingListModel);
    ctx->setContextProperty(QStringLiteral("scheduleRepository"), &scheduleRepository);
    ctx->setContextProperty(QStringLiteral("recordingRepository"), &recordingRepository);
    ctx->setContextProperty(QStringLiteral("bookmarkStore"), &bookmarks);
    ctx->setContextProperty(QStringLiteral("livestreamModel"), &livestreamModel);
    ctx->setContextProperty(QStringLiteral("livestreamRepository"), &livestreamRepository);
    ctx->setContextProperty(QStringLiteral("reminderService"), &reminders);
    ctx->setContextProperty(QStringLiteral("appVersion"), QStringLiteral(APP_VERSION));
    ctx->setContextProperty(QStringLiteral("clock"), &clock);
    ctx->setContextProperty(QStringLiteral("backupService"), &backupService);
    ctx->setContextProperty(QStringLiteral("nowPlaying"), &nowPlaying);
    ctx->setContextProperty(QStringLiteral("downloadService"), &downloads);
    ctx->setContextProperty(QStringLiteral("qtVersion"), QString::fromLatin1(qVersion()));
    ctx->setContextProperty(QStringLiteral("dataDir"), dataDir);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    recordingRepository.loadCache();
    livestreamRepository.loadCache();
    // Einmal beim Start, damit „läuft gerade“ im Fahrplan direkt zum Livestream führt.
    livestreamRepository.refresh();
    scheduleRepository.loadCache();
    scheduleRepository.refresh();
    return app->exec();
}
