// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingstatus.h"
#include "schedulemodel.h"
#include "scheduleparser.h"
#include "voctowebparser.h"
#include "livestreammodel.h"
#include "livestreams.h"

#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QtTest>

using namespace RecordingStatus;

class TestCore : public QObject
{
    Q_OBJECT

private:
    Schedule load()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/schedule2-minimal.json"));
        if (!f.open(QIODevice::ReadOnly))
            qFatal("Testdatei fehlt");
        Schedule s;
        QString err;
        if (!ScheduleParser::parseV2(f.readAll(), &s, &err))
            qFatal("Parser: %s", qPrintable(err));
        return s;
    }

    Status statusOf(const Schedule &s, const QString &guid, bool recorded = false)
    {
        for (const Session &t : s.sessions) {
            if (t.guid == guid)
                return compute(t, s.roomByGuid(t.roomGuid), recorded);
        }
        qFatal("guid fehlt");
        return Unknown;
    }

private slots:
    void isoParsing_data()
    {
        QTest::addColumn<QString>("in");
        QTest::addColumn<qint64>("utc");
        // 2026-12-27T10:00:00Z = 1798365600
        QTest::newRow("Z") << "2026-12-27T10:00:00Z" << qint64(1798365600);
        QTest::newRow("offset") << "2026-12-27T11:00:00+01:00" << qint64(1798365600);
        QTest::newRow("offset ohne Doppelpunkt") << "2026-12-27T11:00:00+0100" << qint64(1798365600);
        QTest::newRow("negativ") << "2026-12-27T05:00:00-05:00" << qint64(1798365600);
        QTest::newRow("Bruchteile") << "2026-12-27T10:00:00.602982+00:00" << qint64(1798365600);
        QTest::newRow("Tageswechsel") << "2026-12-28T00:15:00+01:00" << qint64(1798413300);
        QTest::newRow("ohne Zone") << "2026-12-27T10:00:00" << qint64(-1);
        QTest::newRow("Müll") << "gestern" << qint64(-1);
        QTest::newRow("leer") << "" << qint64(-1);
    }
    void isoParsing()
    {
        QFETCH(QString, in);
        QFETCH(qint64, utc);
        QCOMPARE(ScheduleParser::parseIsoUtc(in), utc);
    }

    void parserReadsFixture()
    {
        const Schedule s = load();
        QCOMPARE(s.acronym, QStringLiteral("40c3"));
        QCOMPARE(s.timeZone, QStringLiteral("Europe/Berlin"));
        QCOMPARE(s.rooms.size(), 4);   // Raum ohne guid ignoriert
        QCOMPARE(s.sessions.size(), 10);  // Event ohne guid ignoriert
        const Room *hall = s.roomByGuid(QStringLiteral("r-hall"));
        QVERIFY(hall);
        QCOMPARE(hall->streamId, QStringLiteral("s1"));
        QVERIFY(hall->linksJson.contains(QStringLiteral("c3nav")));
        const Session &t = s.sessions.first();
        QCOMPARE(t.persons, QStringList() << "tomate" << "LJ");
        QCOMPARE(t.track, QStringLiteral("chaos-community-creations"));
        QCOMPARE(t.startUtc, qint64(1798365600));
        QVERIFY(s.sessions.at(1).doNotRecord);
        QVERIFY(s.sessions.at(5).selfOrganized);
        QVERIFY(s.sessions.at(5).roomGuid.isEmpty());

        QCOMPARE(s.tracks.size(), 3);
        QCOMPARE(s.trackBySlug(QStringLiteral("hardware"))->color, QStringLiteral("#c892d6"));
        QVERIFY(s.trackBySlug(QStringLiteral("ohne-farbe"))->color.isEmpty());
        QCOMPARE(s.days.size(), 2);
        // Congress-Tag 1 läuft bis 06:00 am Folgetag
        QCOMPARE(s.dayIndexFor(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-28T05:59:00+01:00"))), 1);
        QCOMPARE(s.dayIndexFor(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-28T06:00:00+01:00"))), 2);
        QCOMPARE(s.dayIndexFor(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-31T12:00:00+01:00"))), 0);
    }

    void voctowebParser()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/voctoweb-minimal.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QHash<QString, QString> links;
        QString err;
        QVERIFY(VoctowebParser::parseConference(f.readAll(), &links, &err));
        QCOMPARE(links.size(), 2);
        QCOMPARE(links.value("e-hall"), QStringLiteral("https://media.ccc.de/v/40c3-1-hauptsaal"));
        QCOMPARE(links.value("e-dnr"), QStringLiteral("https://media.ccc.de/v/40c3-2-ohne-frontend-link"));
        QVERIFY(!VoctowebParser::parseConference("{\"conferences\": []}", &links, &err));
    }

    void parserRejectsOtherFormats()
    {
        Schedule s;
        QString err;
        QVERIFY(!ScheduleParser::parseV2("{\"schedule\":{\"conference\":{\"days\":[]}}}", &s, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!ScheduleParser::parseV2("kein json", &s, &err));
    }

    void statusRules()
    {
        const Schedule s = load();
        QCOMPARE(statusOf(s, "e-hall"), Yes);              // Regel 5
        QCOMPARE(statusOf(s, "e-dnr"), No);                // Regel 2 vor 5
        QCOMPARE(statusOf(s, "e-dnr", true), Yes);         // Regel 1 vor allem
        QCOMPARE(statusOf(s, "e-ws"), No);                 // Regel 4
        QCOMPARE(statusOf(s, "e-forb"), No);               // Regel 3
        QCOMPARE(statusOf(s, "e-nofeat"), Unknown);        // Regel 7
        QCOMPARE(statusOf(s, "e-sos"), No);                // Regel 6
        QCOMPARE(statusOf(s, "e-unknownroom"), Unknown);   // Regel 7
    }

    void modeVisibility()
    {
        QVERIFY(visibleIn(Remote, Yes) && visibleIn(Remote, Unknown) && !visibleIn(Remote, No));
        QVERIFY(visibleIn(OnEvent, No) && visibleIn(OnEvent, Unknown) && !visibleIn(OnEvent, Yes));
        QVERIFY(visibleIn(All, Yes) && visibleIn(All, No) && visibleIn(All, Unknown));
        QCOMPARE(modeFromString("on_event"), OnEvent);
        QCOMPARE(modeFromString("quatsch", Remote), Remote);
        // Option: Unklare nur im Modus Remote ausblenden
        QVERIFY(!visibleIn(Remote, Unknown, true) && visibleIn(Remote, Yes, true));
        QVERIFY(visibleIn(OnEvent, Unknown, true) && visibleIn(All, Unknown, true));
    }

    // Akzeptanzkriterium 11.2.1
    void modelFiltersByMode()
    {
        ScheduleModel m;
        m.setSchedule(load());
        QCOMPARE(m.totalCount(), 9); // DELETED ausgeblendet
        QCOMPARE(m.rowCount(), 9);

        m.setMode(QStringLiteral("remote"));
        for (int i = 0; i < m.rowCount(); ++i)
            QVERIFY(m.statusAt(i) != No);
        QCOMPARE(m.rowCount(), 5); // hall, canceled, nofeat, unknownroom, day2

        m.setHideUnknown(true);
        for (int i = 0; i < m.rowCount(); ++i)
            QCOMPARE(m.statusAt(i), Yes);
        QCOMPARE(m.rowCount(), 3); // hall, canceled, day2
        m.setHideUnknown(false);

        m.setMode(QStringLiteral("on_event"));
        for (int i = 0; i < m.rowCount(); ++i)
            QVERIFY(m.statusAt(i) != Yes);
        QCOMPARE(m.rowCount(), 6); // dnr, ws, forb, sos, nofeat, unknownroom
    }

    void modelSortsAndFormatsInConferenceZone()
    {
        ScheduleModel m;
        m.setSchedule(load());
        const QModelIndex first = m.index(0);
        // e-hall und e-dnr beginnen gleichzeitig im selben Raum: stabile Reihenfolge der Quelle
        QCOMPARE(m.data(first, ScheduleModel::GuidRole).toString(), QStringLiteral("e-hall"));
        QCOMPARE(m.data(first, ScheduleModel::StartTimeRole).toString(), QStringLiteral("11:00"));
        const QModelIndex last = m.index(m.rowCount() - 1);
        QCOMPARE(m.data(last, ScheduleModel::GuidRole).toString(), QStringLiteral("e-day2"));
        QCOMPARE(m.data(last, ScheduleModel::TrackRole).toString(), QStringLiteral("Hardware"));
        QCOMPARE(m.data(last, ScheduleModel::TrackColorRole).toString(), QStringLiteral("#c892d6"));
        QCOMPARE(m.data(last, ScheduleModel::DayIndexRole).toInt(), 2);
        const QModelIndex nofeat = m.index(m.rowCount() - 2);
        QCOMPARE(m.data(nofeat, ScheduleModel::GuidRole).toString(), QStringLiteral("e-nofeat"));
        QCOMPARE(m.data(nofeat, ScheduleModel::StartTimeRole).toString(), QStringLiteral("00:30"));
        QCOMPARE(m.data(nofeat, ScheduleModel::RoomRole).toString(), QStringLiteral("Assembly X"));
        QCOMPARE(m.data(nofeat, ScheduleModel::DayIndexRole).toInt(), 1); // nach Mitternacht: noch Tag 1
        QVERIFY(m.data(nofeat, ScheduleModel::TrackColorRole).toString().isEmpty()); // ohne Track
    }

    void trackWithoutColorGetsFallback()
    {
        ScheduleModel m;
        m.setSchedule(load());
        for (int i = 0; i < m.rowCount(); ++i) {
            if (m.data(m.index(i), ScheduleModel::GuidRole).toString() == QLatin1String("e-ws")) {
                QCOMPARE(m.data(m.index(i), ScheduleModel::TrackRole).toString(), QStringLiteral("Ohne Farbe"));
                QVERIFY(m.data(m.index(i), ScheduleModel::TrackColorRole).toString().startsWith('#'));
                return;
            }
        }
        QFAIL("e-ws fehlt");
    }

    void recordingsOverrideStatusAndLink()
    {
        ScheduleModel m;
        m.setSchedule(load());
        m.setMode(QStringLiteral("remote"));
        const int before = m.rowCount();
        QHash<QString, QString> links;
        links.insert(QStringLiteral("e-dnr"), QStringLiteral("https://media.ccc.de/v/x"));
        m.setRecordings(links);
        QCOMPARE(m.rowCount(), before + 1);
        QCOMPARE(m.data(m.index(0), ScheduleModel::GuidRole).toString(), QStringLiteral("e-hall"));
        QCOMPARE(m.data(m.index(1), ScheduleModel::MediaUrlRole).toString(), QStringLiteral("https://media.ccc.de/v/x"));
        QVERIFY(m.data(m.index(0), ScheduleModel::MediaUrlRole).toString().isEmpty());
    }

    void dayFilterAndSearch()
    {
        ScheduleModel m;
        m.setSchedule(load());
        QCOMPARE(m.days().size(), 2);
        m.setDayIndex(2);
        QCOMPARE(m.rowCount(), 1);
        m.setDayIndex(1);
        QCOMPARE(m.rowCount(), 8);
        m.setDayIndex(0);
        m.setSearchText(QStringLiteral("  LÖTEN "));  // Untertitel, Groß-/Kleinschreibung egal
        QCOMPARE(m.rowCount(), 1);
        m.setSearchText(QStringLiteral("ada"));       // Person
        QCOMPARE(m.rowCount(), 1);
        m.setSearchText(QStringLiteral("assembly x")); // Raum
        QCOMPARE(m.rowCount(), 1);
        m.setSearchText(QStringLiteral("hardware"));   // Track
        QCOMPARE(m.rowCount(), 1);
        m.setSearchText(QString());
        QCOMPARE(m.rowCount(), 9);
    }

    void voctowebEventPicksHdOriginal()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/voctoweb-event-minimal.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        EventRecordings e;
        QString err;
        QVERIFY2(VoctowebParser::parseEvent(f.readAll(), &e, &err), qPrintable(err));
        QCOMPARE(e.originalLanguage, QStringLiteral("deu"));
        QCOMPARE(e.duration, 2333);
        QCOMPARE(e.recordings.size(), 12);
        auto find = [&e](const QString &folder, const QString &lang) {
            for (const Recording &r : e.recordings)
                if (r.folder == folder && r.language == lang && r.mimeType == QLatin1String("video/mp4"))
                    return r.url;
            return QString();
        };
        QCOMPARE(e.videoUrl(), find("h264-hd", "deu"));                       // Original, eigene HD-Datei
        QCOMPARE(e.videoUrl(QStringLiteral("eng")), find("h264-hd", "eng"));  // Wunschsprache
        QCOMPARE(e.videoUrl(QStringLiteral("fra")), find("h264-hd", "deu"));  // fehlt: Original
        EventRecordings onlySd = e;
        onlySd.recordings.clear();
        for (const Recording &r : e.recordings)
            if (r.folder != QLatin1String("h264-hd"))
                onlySd.recordings << r;
        QCOMPARE(onlySd.videoUrl(), find("h264-sd", "deu-eng-spa"));         // MP4 vor WebM
        QVERIFY(!VoctowebParser::parseEvent("{}", &e, &err));
        QVERIFY(!VoctowebParser::parseEvent("[]", &e, &err));
    }

    void sessionDetailsAndMatrix()
    {
        ScheduleModel m;
        m.setSchedule(load());
        const QVariantMap d = m.sessionDetails(QStringLiteral("e-day2"));
        QCOMPARE(d.value("title").toString(), m.data(m.index(m.rowForGuid("e-day2")), ScheduleModel::TitleRole).toString());
        QCOMPARE(d.value("roomGuid").toString(), QStringLiteral("r-hall"));
        QVERIFY(m.sessionDetails(QStringLiteral("gibt-es-nicht")).isEmpty());
        // Details auch für gefilterte Sessions
        m.setDayIndex(1);
        QVERIFY(!m.sessionDetails(QStringLiteral("e-day2")).isEmpty());

        const QVariantMap day1 = m.matrix(1);
        const QVariantList rooms = day1.value("rooms").toList();
        const QVariantList sessions = day1.value("sessions").toList();
        QVERIFY(rooms.size() >= 2);
        QVERIFY(!sessions.isEmpty());
        for (const QVariant &v : sessions) {
            const QVariantMap s = v.toMap();
            QVERIFY(s.value("room").toInt() >= 0 && s.value("room").toInt() < rooms.size());
            QVERIFY(s.value("endUtc").toDouble() > s.value("startUtc").toDouble());
            QVERIFY(s.value("startUtc").toDouble() >= day1.value("gridStartUtc").toDouble());
            QVERIFY(s.value("guid").toString() != QLatin1String("e-day2"));
        }
        QCOMPARE(m.matrix(2).value("sessions").toList().size(), 1);
        const QVariantList hours = m.matrix(2).value("hours").toList();
        QCOMPARE(hours.value(0).toString(), QStringLiteral("12:00")); // e-day2 beginnt 12:00 Ortszeit
        // Track-Filter wirkt auch in der Matrix
        m.setTrackHidden(QStringLiteral("Hardware"), true);
        QCOMPARE(m.matrix(2).value("sessions").toList().size(), 0);
        QVERIFY(m.matrix(2).value("rooms").toList().isEmpty());
    }

    void trackFilter()
    {
        ScheduleModel m;
        QSignalSpy tracksChanged(&m, &ScheduleModel::tracksChanged);
        m.setSchedule(load());
        QCOMPARE(tracksChanged.count(), 1);
        const QVariantList tracks = m.tracks();
        QCOMPARE(tracks.size(), 4); // Chaos Community Creations, Hardware, Ohne Farbe, ohne Track
        QCOMPARE(tracks.last().toMap().value("key").toString(), QString());
        QCOMPARE(tracks.last().toMap().value("name").toString(), QStringLiteral("Ohne Track"));
        int total = 0;
        for (const QVariant &v : tracks)
            total += v.toMap().value("count").toInt();
        QCOMPARE(total, m.totalCount());

        m.setTrackHidden(QStringLiteral("Hardware"), true);
        QCOMPARE(m.rowCount(), 8); // e-day2 fehlt
        QCOMPARE(m.rowForGuid(QStringLiteral("e-day2")), -1);
        QCOMPARE(m.hiddenTracks(), QStringList() << QStringLiteral("Hardware"));
        m.setTrackHidden(QString(), true); // alle ohne Track
        QVERIFY(m.rowCount() < 8);
        for (int i = 0; i < m.rowCount(); ++i)
            QVERIFY(!m.data(m.index(i), ScheduleModel::TrackRole).toString().isEmpty());
        bool hiddenFlag = false;
        for (const QVariant &v : m.tracks())
            hiddenFlag = hiddenFlag || (v.toMap().value("key").toString() == "Hardware" && v.toMap().value("hidden").toBool());
        QVERIFY(hiddenFlag);
        m.showAllTracks();
        QCOMPARE(m.rowCount(), 9);

        // Watchlist zeigt markierte Sessions auch aus ausgeblendeten Tracks
        ScheduleModel w(true);
        w.setSchedule(load());
        w.setHiddenTracks(QStringList() << QStringLiteral("Hardware"));
        w.setMarked(QStringLiteral("e-day2"), true);
        QCOMPARE(w.rowCount(), 1);
    }

    void rowForTime()
    {
        ScheduleModel m;
        QCOMPARE(m.rowForTime(0), -1);
        m.setSchedule(load());
        QCOMPARE(m.rowForTime(0), 0);
        // 27.12. 12:30 Ortszeit: hall/dnr (bis 11:30/12:00) vorbei, ws (12:00-13:00) läuft
        const int row = m.rowForTime(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T12:30:00+01:00")));
        QCOMPARE(m.data(m.index(row), ScheduleModel::StartTimeRole).toString(), QStringLiteral("12:00"));
        QCOMPARE(m.rowForTime(ScheduleParser::parseIsoUtc(QStringLiteral("2027-01-01T00:00:00Z"))), m.rowCount() - 1);
    }

    void markingAndWatchlist()
    {
        const Schedule s = load();
        ScheduleModel schedule;
        ScheduleModel watchlist(true);
        schedule.setSchedule(s);
        watchlist.setSchedule(s);
        watchlist.setMode(QStringLiteral("remote")); // Watchlist ignoriert Modus und Tag (ADR-003)
        watchlist.setDayIndex(2);
        QCOMPARE(watchlist.rowCount(), 0);

        QSignalSpy changed(&schedule, &QAbstractItemModel::dataChanged);
        QSignalSpy reset(&schedule, &QAbstractItemModel::modelReset);
        schedule.setMarked(QStringLiteral("e-sos"), true);
        watchlist.setMarked(QStringLiteral("e-sos"), true);
        watchlist.setMarked(QStringLiteral("e-hall"), true);
        QCOMPARE(changed.count(), 1); // Fahrplan: nur die Zeile, kein Reset (Liste springt nicht)
        QCOMPARE(reset.count(), 0);
        QCOMPARE(watchlist.rowCount(), 2);
        QCOMPARE(watchlist.data(watchlist.index(0), ScheduleModel::GuidRole).toString(), QStringLiteral("e-hall"));
        QVERIFY(watchlist.data(watchlist.index(0), ScheduleModel::MarkedRole).toBool());

        watchlist.setMarked(QStringLiteral("e-hall"), false);
        QCOMPARE(watchlist.rowCount(), 1);
    }

    static LiveConference loadStreams()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/streams-minimal.json"));
        if (!f.open(QIODevice::ReadOnly))
            qFatal("streams-minimal.json fehlt");
        LiveConference c;
        bool found = false;
        QString err;
        if (!LivestreamParser::parse(f.readAll(), QStringLiteral("40c3"), &c, &found, &err) || !found)
            qFatal("streams-minimal.json nicht lesbar: %s", qPrintable(err));
        return c;
    }

    void livestreamParser()
    {
        const LiveConference c = loadStreams();
        QCOMPARE(c.title, QStringLiteral("40C3: Test"));
        QVERIFY(c.streaming);
        QCOMPARE(c.rooms.size(), 3); // Raum ohne slug ignoriert
        const LiveRoom &hall = c.rooms.at(0);
        QCOMPARE(hall.name, QStringLiteral("Hall"));
        QCOMPARE(hall.group, QStringLiteral("Main Halls"));
        QCOMPARE(hall.videoUrl(), QStringLiteral("https://cdn.example/hd.m3u8")); // größtes Video
        QCOMPARE(hall.videoUrl(true), QStringLiteral("https://cdn.example/hd-tr.m3u8"));
        QCOMPARE(hall.audioUrl(), QStringLiteral("https://cdn.example/a.m3u8"));
        QVERIFY(hall.hasTranslation());
        QVERIFY(hall.current.isSession());
        QCOMPARE(hall.current.startUtc, ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T11:00:00+01:00")));
        QCOMPARE(hall.current.startText, QStringLiteral("11:00"));
        QCOMPARE(hall.next.title, QStringLiteral("Danach"));
        const LiveRoom &lounge = c.rooms.at(1);
        QVERIFY(!lounge.current.isSession());
        QCOMPARE(lounge.current.special, QStringLiteral("gap"));
        QVERIFY(!lounge.next.isValid());
        QVERIFY(lounge.videoUrl(true).isEmpty() && !lounge.hasTranslation());
        QCOMPARE(c.rooms.at(2).name, QStringLiteral("beamer")); // ohne display: slug
        QVERIFY(c.rooms.at(2).videoUrl().isEmpty());

        // Andere Veranstaltung oder keine: kein Fehler, nur nicht gefunden
        LiveConference none;
        bool found = true;
        QString err;
        QVERIFY(LivestreamParser::parse("[]", QStringLiteral("40c3"), &none, &found, &err));
        QVERIFY(!found);
        QVERIFY(!LivestreamParser::parse("{}", QStringLiteral("40c3"), &none, &found, &err));
        QVERIFY(!LivestreamParser::parse("kaputt", QStringLiteral("40c3"), &none, &found, &err));
    }

    void livestreamModel()
    {
        LivestreamModel m;
        QSignalSpy reset(&m, &QAbstractItemModel::modelReset);
        m.setConference(loadStreams());
        QCOMPARE(m.rowCount(), 3);
        QCOMPARE(reset.count(), 1);
        m.setSchedule(load());
        const QModelIndex hall = m.index(0);
        QCOMPARE(m.data(hall, LivestreamModel::CurrentTrackColorRole).toString(), QStringLiteral("#c892d6"));
        QCOMPARE(m.data(hall, LivestreamModel::CurrentGuidRole).toString(), QStringLiteral("e-hall"));
        QVERIFY(m.data(m.index(1), LivestreamModel::CurrentGuidRole).toString().isEmpty()); // Pause
        QCOMPARE(m.data(m.index(1), LivestreamModel::CurrentSpecialRole).toString(), QStringLiteral("gap"));
        QCOMPARE(m.rowForRoom(QStringLiteral("r-lounge")), 1);
        QCOMPARE(m.rowForRoom(QStringLiteral("hall")), 0);
        QCOMPARE(m.rowForRoom(QStringLiteral("r-hall-x")), -1);
        QCOMPARE(m.get(0).value("videoUrl").toString(), QStringLiteral("https://cdn.example/hd.m3u8"));

        QVERIFY(!m.data(hall, LivestreamModel::CurrentMarkedRole).toBool());
        m.setMarked(QStringLiteral("e-hall"), true);
        QVERIFY(m.data(hall, LivestreamModel::CurrentMarkedRole).toBool());

        // Gleiche Räume: kein Reset, die Liste springt beim Aktualisieren nicht
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        m.setConference(loadStreams());
        QCOMPARE(reset.count(), 1);
        QCOMPARE(changed.count(), 1);
        m.setConference(LiveConference());
        QCOMPARE(m.rowCount(), 0);
        QCOMPARE(reset.count(), 2);
    }

    // Optional: CHAOSFISH_REAL_STREAMS=<entpackte streams/v2.json>
    void realStreamsIfAvailable()
    {
        const QByteArray path = qgetenv("CHAOSFISH_REAL_STREAMS");
        if (path.isEmpty())
            QSKIP("CHAOSFISH_REAL_STREAMS nicht gesetzt");
        QFile f(QString::fromLocal8Bit(path));
        QVERIFY(f.open(QIODevice::ReadOnly));
        LiveConference c;
        bool found = false;
        QString err;
        QVERIFY2(LivestreamParser::parse(f.readAll(), QStringLiteral("40c3"), &c, &found, &err), qPrintable(err));
        QVERIFY(found);
        int video = 0;
        for (const LiveRoom &r : c.rooms)
            video += r.videoUrl().isEmpty() ? 0 : 1;
        qInfo("%d Räume, %d mit Video, erster: %s / %s", c.rooms.size(), video,
              qPrintable(c.rooms.value(0).name), qPrintable(c.rooms.value(0).videoUrl()));
        QVERIFY(video > 0);
    }

    void positionHelpers()
    {
        ScheduleModel m;
        m.setSchedule(load());
        const int row = m.rowForGuid(QStringLiteral("e-sos"));
        QVERIFY(row > 0);
        QCOMPARE(m.guidAt(row), QStringLiteral("e-sos"));
        QCOMPARE(m.rowForGuid(QStringLiteral("gibt-es-nicht")), -1);
        QVERIFY(m.guidAt(-1).isEmpty());
        QVERIFY(m.sessionByGuid(QStringLiteral("e-sos")));
    }

    void recordingsWithoutRowChangeDoNotReset()
    {
        ScheduleModel m;
        m.setSchedule(load()); // Modus Alle: Aufzeichnungen ändern keine Zeilen
        QSignalSpy reset(&m, &QAbstractItemModel::modelReset);
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        QHash<QString, QString> links;
        links.insert(QStringLiteral("e-sos"), QStringLiteral("https://media.ccc.de/v/y"));
        m.setRecordings(links);
        QCOMPARE(reset.count(), 0);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(m.data(m.index(m.rowForGuid("e-sos")), ScheduleModel::RecordingStatusRole).toString(), QStringLiteral("YES"));
    }
    // Optional: echte Daten, z. B.
    // CHAOSFISH_REAL_SCHEDULE=<entpackte schedule.v2.json> ./tst_core
    void realScheduleIfAvailable()
    {
        const QByteArray path = qgetenv("CHAOSFISH_REAL_SCHEDULE");
        if (path.isEmpty())
            QSKIP("CHAOSFISH_REAL_SCHEDULE nicht gesetzt");
        QFile f(QString::fromLocal8Bit(path));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QElapsedTimer timer;
        timer.start();
        Schedule s;
        QString err;
        QVERIFY2(ScheduleParser::parseV2(f.readAll(), &s, &err), qPrintable(err));
        const qint64 ms = timer.elapsed();
        int yes = 0, no = 0, unknown = 0, badTime = 0;
        for (const Session &t : s.sessions) {
            switch (compute(t, s.roomByGuid(t.roomGuid), false)) {
            case Yes: ++yes; break;
            case No: ++no; break;
            case Unknown: ++unknown; break;
            }
            if (t.startUtc < 0 || t.endUtc < t.startUtc)
                ++badTime;
        }
        qInfo("%d Sessions, %d Räume, YES %d, NO %d, UNKNOWN %d, ungültige Zeiten %d, Parsen %lld ms",
              s.sessions.size(), s.rooms.size(), yes, no, unknown, badTime, ms);
        QCOMPARE(badTime, 0);

        ScheduleModel m;
        m.setSchedule(s);
        for (const Day &d : s.days) {
            QElapsedTimer mt;
            mt.start();
            const QVariantMap mx = m.matrix(d.index);
            const qint64 hours = qint64(mx.value("endUtc").toDouble() - mx.value("gridStartUtc").toDouble()) / 3600;
            qInfo("Matrix Tag %d: %d Räume, %d Sessions, %lld h, %lld ms", d.index, mx.value("rooms").toList().size(),
                  mx.value("sessions").toList().size(), hours, mt.elapsed());
        }
        m.setMode(QStringLiteral("remote"));
        qInfo("Matrix Tag 2 Remote: %d Räume", m.matrix(2).value("rooms").toList().size());
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
