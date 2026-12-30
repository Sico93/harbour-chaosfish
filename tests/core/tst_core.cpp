// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingstatus.h"
#include "schedulemodel.h"
#include "scheduleparser.h"
#include "voctowebparser.h"
#include "livestreammodel.h"
#include "livestreams.h"
#include "notices.h"
#include "progress.h"
#include "languages.h"
#include "recordinglistmodel.h"
#include "exchange.h"
#include "richtext.h"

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

        f.seek(0);
        QHash<QString, int> views;
        QVERIFY(VoctowebParser::parseConference(f.readAll(), &links, &err, &views));
        QCOMPARE(views.size(), 2);
        QCOMPARE(views.value("e-hall"), 120);
        QCOMPARE(views.value("e-dnr"), 4500);
    }

    void markdownToStyledText()
    {
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("Erster Absatz\nzweite Zeile\n\nZweiter")),
                 QStringLiteral("Erster Absatz<br>zweite Zeile<br><br>Zweiter"));
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("## Agenda\n- eins\n* zwei")),
                 QStringLiteral("<b>Agenda</b><br><br>• eins<br>• zwei"));
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("**fett** und *kursiv*, a*b nicht, snake_case_bleibt")),
                 QStringLiteral("<b>fett</b> und <i>kursiv</i>, a*b nicht, snake_case_bleibt"));
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("[Folien](https://example.org/a?x=1&y=2) und https://ccc.de.")),
                 QStringLiteral("<a href=\"https://example.org/a?x=1&amp;y=2\">Folien</a> und "
                                "<a href=\"https://ccc.de\">https://ccc.de</a>."));
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("<script>x</script> `code`")),
                 QStringLiteral("&lt;script&gt;x&lt;/script&gt; code"));
        QCOMPARE(RichText::fromMarkdown(QStringLiteral("a\n\n---\n\nb")), QStringLiteral("a<br><br>b"));
        QCOMPARE(RichText::fromMarkdown(QString()), QString());
    }

    void descriptionInDetails()
    {
        ScheduleModel m;
        m.setSchedule(load());
        const Session *hall = m.sessionByGuid(QStringLiteral("e-hall"));
        QVERIFY(hall);
        QCOMPARE(hall->abstract, QStringLiteral("Kurz gesagt."));
        QCOMPARE(hall->descriptions.size(), 2);
        const QVariantMap ws = m.sessionDetails(QStringLiteral("e-ws"));
        QCOMPARE(ws.value("abstractText").toString(), QStringLiteral("Bring Lötkolben mit."));
        QCOMPARE(ws.value("descriptionText").toString(), QStringLiteral("Wir <i>löten</i>."));
        // Deutsche Beschreibung beginnt mit der Kurzfassung: nicht doppelt zeigen (Oberfläche Deutsch)
        QLocale::setDefault(QLocale(QLocale::German));
        const QVariantMap de = m.sessionDetails(QStringLiteral("e-hall"));
        QCOMPARE(de.value("descriptionText").toString(), QStringLiteral("Kurz gesagt. Und mehr."));
        QVERIFY(de.value("abstractText").toString().isEmpty());
        QLocale::setDefault(QLocale(QLocale::English));
        const QVariantMap en = m.sessionDetails(QStringLiteral("e-hall"));
        QCOMPARE(en.value("descriptionText").toString(), QStringLiteral("Long <b>text</b>."));
        QCOMPARE(en.value("abstractText").toString(), QStringLiteral("Kurz gesagt."));
        QLocale::setDefault(QLocale::system());
    }

    void descriptionLanguageChoice()
    {
        Session s;
        s.languages << QStringLiteral("en");
        s.descriptions.insert(QStringLiteral("en"), QStringLiteral(" english "));
        QCOMPARE(s.descriptionFor(QStringLiteral("de")), QStringLiteral("english"));
        s.descriptions.insert(QStringLiteral("de"), QStringLiteral("deutsch"));
        QCOMPARE(s.descriptionFor(QStringLiteral("de")), QStringLiteral("deutsch"));
        QCOMPARE(s.descriptionFor(QStringLiteral("fr")), QStringLiteral("english"));
        Session plain;
        plain.descriptions.insert(QString(), QStringLiteral("nur Text"));
        QCOMPARE(plain.descriptionFor(QStringLiteral("de")), QStringLiteral("nur Text"));
        Session other;
        other.descriptions.insert(QStringLiteral("es"), QStringLiteral("español"));
        QCOMPARE(other.descriptionFor(QStringLiteral("de")), QStringLiteral("español"));
        QCOMPARE(Session().descriptionFor(QStringLiteral("de")), QString());
    }

    // Austauschformat Version 2 (ADR-015): hin und zurück, jede Session einmal
    void exchangeRoundTrip()
    {
        ExchangeFile in;
        in.kind = QString::fromLatin1(Exchange::KindList);
        in.exportedAt = 1798410000;
        ExchangeList hw;
        hw.id = Exchange::newId();
        hw.name = QStringLiteral("Hardware");
        hw.createdAt = 1798329600;   // 2026-12-27T00:00:00Z
        ExchangeEntry e1;
        e1.guid = QStringLiteral("e-hall");
        e1.addedAt = 1798330000;
        hw.entries << e1;
        ExchangeList fun = hw;
        fun.id = Exchange::newId();
        fun.name = QStringLiteral("Spaß");
        in.lists << hw << fun;
        ExchangeSession s;
        s.guid = QStringLiteral("e-hall");
        s.conference = QStringLiteral("40c3");
        s.title = QStringLiteral("Hauptsaal");
        s.startUtc = 1798362000;
        s.progress.positionMs = 1260000;
        s.progress.durationMs = 3600000;
        s.progress.lastWatchedAt = 1798400000;
        ExchangeSession bare;
        bare.guid = QStringLiteral("e-dnr");
        in.sessions << s << bare;

        const QByteArray json = Exchange::toJson(in);
        QVERIFY(json.contains("\"format\": \"chaosfish\""));
        QVERIFY(json.contains("2026-12-27T00:00:00Z"));
        QCOMPARE(json.count("\"position_ms\""), 1);   // e-hall steht auf zwei Listen, Fortschritt einmal
        QVERIFY(!json.contains("\"default\""));

        ExchangeFile out;
        QString err;
        QVERIFY2(Exchange::parse(json, &out, &err), qPrintable(err));
        QCOMPARE(out.version, 2);
        QCOMPARE(out.kind, QStringLiteral("list"));
        QCOMPARE(out.lists.size(), 2);
        QCOMPARE(out.lists.at(0).id, hw.id);
        QVERIFY(!hw.id.contains(QLatin1Char('{')));
        QCOMPARE(out.lists.at(1).name, QStringLiteral("Spaß"));
        QCOMPARE(out.lists.at(0).createdAt, hw.createdAt);
        QCOMPARE(out.lists.at(0).entries.size(), 1);
        QCOMPARE(out.lists.at(0).entries.at(0).addedAt, e1.addedAt);
        QCOMPARE(out.sessions.size(), 2);
        const ExchangeSession *hall = out.session(QStringLiteral("e-hall"));
        QVERIFY(hall);
        QCOMPARE(hall->title, s.title);
        QCOMPARE(hall->conference, s.conference);
        QCOMPARE(hall->startUtc, s.startUtc);
        QCOMPARE(hall->progress.positionMs, s.progress.positionMs);
        QCOMPARE(hall->progress.lastWatchedAt, s.progress.lastWatchedAt);
        QCOMPARE(out.session(QStringLiteral("e-dnr"))->startUtc, qint64(-1));
        QVERIFY(!out.session(QStringLiteral("e-dnr"))->progress.isValid());
        QCOMPARE(out.progressCount(), 1);

        QVERIFY(!Exchange::parse("kein json", &out, &err));
        QVERIFY(!Exchange::parse("{\"format\": \"c3media-backup\", \"version\": 1, \"sessions\": []}", &out, &err));
        QVERIFY(!Exchange::parse("{\"format\": \"chaosfish\", \"version\": 3, \"lists\": [], \"sessions\": []}", &out, &err));
        QVERIFY(err.contains(QStringLiteral("newer")));
        QVERIFY(!Exchange::parse("{\"format\": \"chaosfish\", \"version\": 2, \"sessions\": []}", &out, &err));
        // Listen ohne id und doppelte Einträge fallen weg
        QVERIFY(Exchange::parse("{\"format\": \"chaosfish\", \"version\": 2, \"lists\": [{\"name\": \"x\"},"
                                " {\"id\": \"a\", \"sessions\": [{\"guid\": \"g\"}, {\"guid\": \"g\"}]}], \"sessions\": []}",
                                &out, &err));
        QCOMPARE(out.lists.size(), 1);
        QCOMPARE(out.lists.at(0).entries.size(), 1);
        QCOMPARE(out.lists.at(0).name, QStringLiteral("Liste"));
    }

    // Alte Sicherung (ADR-010, Version 1) wird weiter gelesen: Markierungen auf die Standardliste
    void exchangeReadsVersion1()
    {
        const QByteArray v1 =
            "{\"format\": \"chaosfish-backup\", \"version\": 1, \"exported_at\": \"2026-12-29T00:00:00Z\","
            " \"conference\": \"40c3\", \"sessions\": ["
            " {\"guid\": \"a\", \"title\": \"A\", \"marked_at\": \"2026-12-27T00:00:00Z\","
            "  \"position_ms\": 1000, \"duration_ms\": 2000, \"watched_at\": null, \"last_watched_at\": \"2026-12-28T00:00:00Z\"},"
            " {\"guid\": \"b\", \"marked_at\": null, \"position_ms\": 2000, \"duration_ms\": 2000,"
            "  \"watched_at\": \"2026-12-28T00:00:00Z\", \"last_watched_at\": \"2026-12-28T00:00:00Z\"},"
            " {\"title\": \"ohne guid\"}]}";
        ExchangeFile f;
        QString err;
        QVERIFY2(Exchange::parse(v1, &f, &err), qPrintable(err));
        QCOMPARE(f.version, 1);
        QCOMPARE(f.kind, QStringLiteral("backup"));
        QCOMPARE(f.lists.size(), 1);
        QVERIFY(f.lists.at(0).id.isEmpty());          // = Standardliste
        QCOMPARE(f.lists.at(0).entries.size(), 1);
        QCOMPARE(f.lists.at(0).entries.at(0).guid, QStringLiteral("a"));
        QCOMPARE(f.lists.at(0).entries.at(0).addedAt, qint64(1798329600));
        QCOMPARE(f.sessions.size(), 2);
        QCOMPARE(f.session(QStringLiteral("a"))->conference, QStringLiteral("40c3"));
        QVERIFY(f.session(QStringLiteral("b"))->progress.watchedAt > 0);
        QVERIFY(!Exchange::parse("{\"format\": \"chaosfish-backup\", \"version\": 2, \"sessions\": []}", &f, &err));
        QVERIFY(!Exchange::parse("{\"format\": \"chaosfish-backup\", \"version\": 1}", &f, &err));
    }

    // Fortschritt beim Einlesen (ADR-015): weitester Stand, Stand aus der Datei, gesehen bleibt
    void exchangeProgressRules()
    {
        ProgressEntry local;
        local.positionMs = 100000;
        local.durationMs = 1000000;
        local.lastWatchedAt = 300;          // lokal neuer, aber weniger weit
        ProgressEntry incoming;
        incoming.positionMs = 500000;
        incoming.durationMs = 1000000;
        incoming.lastWatchedAt = 200;

        // weitester Stand gewinnt, egal wie alt
        QCOMPARE(Exchange::furthest(local, incoming).positionMs, qint64(500000));
        QCOMPARE(Exchange::furthest(incoming, local).positionMs, qint64(500000));
        // Gleichstand: lokal bleibt
        ProgressEntry same = local;
        same.lastWatchedAt = 999;
        QCOMPARE(Exchange::furthest(local, same).lastWatchedAt, qint64(300));
        // leere Seiten
        QCOMPARE(Exchange::furthest(local, ProgressEntry()).positionMs, qint64(100000));
        QCOMPARE(Exchange::furthest(ProgressEntry(), incoming).positionMs, qint64(500000));
        // Anteil statt Millisekunden, wenn die Dauern verschieden sind
        ProgressEntry shortOne;
        shortOne.positionMs = 300000;
        shortOne.durationMs = 400000;       // 75 %
        QCOMPARE(Exchange::furthest(incoming, shortOne).positionMs, qint64(300000));

        // gesehen schlägt jede Position
        ProgressEntry seen;
        seen.positionMs = 50000;            // erneut angefangen
        seen.durationMs = 1000000;
        seen.watchedAt = 150;
        seen.lastWatchedAt = 150;
        ProgressEntry m = Exchange::furthest(incoming, seen);
        QCOMPARE(m.positionMs, qint64(50000));
        QCOMPARE(m.watchedAt, qint64(150));
        m = Exchange::furthest(seen, incoming);
        QCOMPARE(m.positionMs, qint64(50000));
        // beide gesehen: das frühere Datum zählt
        ProgressEntry seenLater = seen;
        seenLater.watchedAt = 190;
        seenLater.positionMs = 900000;
        QCOMPARE(Exchange::furthest(seenLater, seen).watchedAt, qint64(150));

        // Stand aus der Datei ersetzt auch einen weiteren lokalen Stand, gesehen bleibt
        ProgressEntry f = Exchange::fromFile(seen, local);
        QCOMPARE(f.positionMs, qint64(100000));
        QCOMPARE(f.watchedAt, qint64(150));
        QCOMPARE(Exchange::fromFile(local, ProgressEntry()).positionMs, qint64(100000));
        // Dauer fehlt in der Datei: lokale übernehmen
        ProgressEntry noDuration;
        noDuration.positionMs = 60000;
        QCOMPARE(Exchange::fromFile(local, noDuration).durationMs, qint64(1000000));
        QCOMPARE(Exchange::furthest(ProgressEntry(), noDuration).durationMs, qint64(0));

        // Unterschied nur, wenn die Datei etwas hat und Position oder gesehen abweichen
        QVERIFY(Exchange::differs(local, incoming));
        QVERIFY(!Exchange::differs(local, same));
        QVERIFY(!Exchange::differs(local, ProgressEntry()));
        QVERIFY(Exchange::differs(ProgressEntry(), incoming));
        QVERIFY(Exchange::sameProgress(local, local));
        QVERIFY(!Exchange::sameProgress(local, same));
    }

    void exchangeFileNames()
    {
        QCOMPARE(Exchange::fileSafeName(QStringLiteral("Hardware am Tag 2!")), QStringLiteral("hardware-am-tag-2"));
        QCOMPARE(Exchange::fileSafeName(QStringLiteral("../../etc")), QStringLiteral("etc"));
        QCOMPARE(Exchange::fileSafeName(QStringLiteral("  ")), QStringLiteral("liste"));
        QVERIFY(Exchange::fileSafeName(QString(100, QLatin1Char('x'))).size() <= 40);
        QVERIFY(Exchange::newId() != Exchange::newId());
        QCOMPARE(Exchange::newId().size(), 36);
    }

    // Seite „Aufzeichnungen“: nur Sessions mit Aufzeichnung, meistgesehen zuerst bzw. neueste zuerst
    void recordingListSortsByViews()
    {
        ScheduleModel source;
        source.setSchedule(load());
        RecordingListModel list;
        list.setSourceModel(&source);
        QCOMPARE(list.rowCount(), 0);

        QSignalSpy count(&list, &RecordingListModel::countChanged);
        QHash<QString, QString> links;
        links.insert(QStringLiteral("e-hall"), QStringLiteral("https://media.ccc.de/v/a"));
        links.insert(QStringLiteral("e-dnr"), QStringLiteral("https://media.ccc.de/v/b"));
        links.insert(QStringLiteral("e-sos"), QStringLiteral("https://media.ccc.de/v/c"));
        source.setRecordings(links);
        QCOMPARE(list.rowCount(), 3);
        QVERIFY(count.count() > 0);

        auto guids = [&list]() {
            QStringList out;
            for (int row = 0; row < list.rowCount(); ++row)
                out << list.index(row, 0).data(ScheduleModel::GuidRole).toString();
            return out;
        };
        auto start = [&source](const char *guid) {
            return source.sessionByGuid(QString::fromLatin1(guid))->startUtc;
        };

        QHash<QString, int> views;
        views.insert(QStringLiteral("e-hall"), 10);
        views.insert(QStringLiteral("e-dnr"), 900);
        views.insert(QStringLiteral("e-sos"), 50);
        source.setViewCounts(views);
        QCOMPARE(guids(), QStringList() << "e-dnr" << "e-sos" << "e-hall");
        QCOMPARE(list.index(0, 0).data(ScheduleModel::ViewCountRole).toInt(), 900);

        // Neue Klickzahlen sortieren um
        views.insert(QStringLiteral("e-hall"), 5000);
        source.setViewCounts(views);
        QCOMPARE(guids().first(), QStringLiteral("e-hall"));

        // Neueste zuerst: nach Beginn absteigend
        list.setSortOrder(QStringLiteral("newest"));
        QCOMPARE(list.sortOrder(), QStringLiteral("newest"));
        const QStringList newest = guids();
        for (int i = 1; i < newest.size(); ++i)
            QVERIFY(start(qPrintable(newest.at(i - 1))) >= start(qPrintable(newest.at(i))));

        // Aufzeichnung verschwindet wieder
        links.remove(QStringLiteral("e-sos"));
        source.setRecordings(links);
        QCOMPARE(list.rowCount(), 2);
        QVERIFY(!guids().contains(QStringLiteral("e-sos")));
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
        bool usedOriginal = false;
        e.videoUrl(QStringLiteral("eng"), &usedOriginal);
        QVERIFY(!usedOriginal);
        e.videoUrl(QStringLiteral("fra"), &usedOriginal);
        QVERIFY(usedOriginal);
        e.videoUrl(QString(), &usedOriginal);
        QVERIFY(!usedOriginal);
        EventRecordings onlySd = e;
        onlySd.recordings.clear();
        for (const Recording &r : e.recordings)
            if (r.folder != QLatin1String("h264-hd"))
                onlySd.recordings << r;
        QCOMPARE(onlySd.videoUrl(), find("h264-sd", "deu-eng-spa"));         // MP4 vor WebM
        QVERIFY(!VoctowebParser::parseEvent("{}", &e, &err));
        QVERIFY(!VoctowebParser::parseEvent("[]", &e, &err));
    }

    void voctowebDownloadPicksQuality()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/voctoweb-event-minimal.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        EventRecordings e;
        QString err;
        QVERIFY2(VoctowebParser::parseEvent(f.readAll(), &e, &err), qPrintable(err));
        bool usedOriginal = true;

        Recording r = e.downloadRecording(QStringLiteral("hd"), QString(), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("h264-hd"));
        QCOMPARE(r.language, QStringLiteral("deu"));
        QCOMPARE(r.sizeMb, 361);
        QVERIFY(!usedOriginal);
        r = e.downloadRecording(QStringLiteral("hd"), QStringLiteral("eng"), &usedOriginal);
        QCOMPARE(r.language, QStringLiteral("eng"));
        QVERIFY(!usedOriginal);

        // SD gibt es nur als Mehrspur: Es läuft das Original
        r = e.downloadRecording(QStringLiteral("sd"), QString(), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("h264-sd"));
        QCOMPARE(r.sizeMb, 175);
        QVERIFY(!usedOriginal);
        r = e.downloadRecording(QStringLiteral("sd"), QStringLiteral("eng"), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("h264-sd"));
        QVERIFY(usedOriginal);

        // Audio: MP3 vor Opus, Übersetzung als eigene Datei
        r = e.downloadRecording(QStringLiteral("audio"), QString(), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("mp3"));
        QCOMPARE(r.sizeMb, 36);
        QVERIFY(r.isAudio() && !usedOriginal);
        r = e.downloadRecording(QStringLiteral("audio"), QStringLiteral("eng"), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("mp3-translated"));
        QVERIFY(!usedOriginal);
        r = e.downloadRecording(QStringLiteral("audio"), QStringLiteral("fra"), &usedOriginal);
        QCOMPARE(r.folder, QStringLiteral("mp3"));
        QVERIFY(usedOriginal);

        // Ohne SD und Audio: nächstbessere Stufe
        EventRecordings onlyHd = e;
        onlyHd.recordings.clear();
        for (const Recording &x : e.recordings)
            if (x.folder == QLatin1String("h264-hd"))
                onlyHd.recordings << x;
        QCOMPARE(onlyHd.downloadRecording(QStringLiteral("sd")).folder, QStringLiteral("h264-hd"));
        QCOMPARE(onlyHd.downloadRecording(QStringLiteral("audio")).folder, QStringLiteral("h264-hd"));
        QVERIFY(EventRecordings().downloadRecording(QStringLiteral("hd")).url.isEmpty());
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

    static const Session *byGuid(const Schedule &s, const char *guid)
    {
        for (const Session &x : s.sessions)
            if (x.guid == QLatin1String(guid))
                return &x;
        return nullptr;
    }

    void reminderWarningAndStart()
    {
        const Schedule s = load();
        const QTimeZone zone("Europe/Berlin");
        const Session *hall = byGuid(s, "e-hall");
        QVERIFY(hall);
        QHash<QString, SeenState> marked;
        marked.insert("e-hall", SeenState());

        // 5 min vorher, Remote: Vorwarnung ohne Raum, Antippen öffnet den Stream
        auto r = ReminderPlanner::due(s, marked, Remote, 10, hall->startUtc - 5 * 60, zone);
        QCOMPARE(r.notices.size(), 1);
        QCOMPARE(r.notices.at(0).kind, Notice::Warning);
        QCOMPARE(r.notices.at(0).summary, QStringLiteral("In 5 min: ") + hall->title);
        QVERIFY(r.notices.at(0).body.isEmpty());
        QVERIFY(r.notices.at(0).openLive);
        QCOMPARE(r.nextDueUtc, hall->startUtc);
        marked = r.updated;
        QCOMPARE(ReminderPlanner::due(s, marked, Remote, 10, hall->startUtc - 4 * 60, zone).notices.size(), 0);

        // Zum Beginn: Startmeldung, bei „Alle“ mit Raum
        r = ReminderPlanner::due(s, marked, All, 10, hall->startUtc + 60, zone);
        QCOMPARE(r.notices.size(), 1);
        QCOMPARE(r.notices.at(0).kind, Notice::Start);
        QCOMPARE(r.notices.at(0).summary, QStringLiteral("Live now: ") + hall->title);
        QCOMPARE(r.notices.at(0).body, QStringLiteral("access"));
        marked = r.updated;
        QCOMPARE(ReminderPlanner::due(s, marked, All, 10, hall->startUtc + 120, zone).notices.size(), 0);

        // Verschoben: neue Startzeit, neue Meldungen
        Schedule moved = s;
        for (Session &x : moved.sessions)
            if (x.guid == QLatin1String("e-hall"))
                x.startUtc += 3600;
        QCOMPARE(ReminderPlanner::due(moved, marked, All, 10, hall->startUtc + 3600 - 60, zone).notices.size(), 1);
        // „(moved event)“: keine Erinnerung mehr an die alte Hülle
        Schedule movedShell = s;
        for (Session &x : movedShell.sessions)
            if (x.guid == hall->guid)
                x.title = QStringLiteral("(moved event)");
        QCOMPARE(ReminderPlanner::due(movedShell, marked, All, 10, hall->startUtc - 5 * 60, zone).notices.size(), 0);
    }

    void reminderModesAndEdgeCases()
    {
        const Schedule s = load();
        const QTimeZone zone("Europe/Berlin");
        const Session *hall = byGuid(s, "e-hall");
        QHash<QString, SeenState> marked;
        marked.insert("e-hall", SeenState());

        // On Event: Vorwarnung mit Raum, keine Startmeldung
        auto r = ReminderPlanner::due(s, marked, OnEvent, 10, hall->startUtc - 60, zone);
        QCOMPARE(r.notices.size(), 1);
        QCOMPARE(r.notices.at(0).body, QStringLiteral("access"));
        QVERIFY(!r.notices.at(0).openLive);
        QCOMPARE(ReminderPlanner::due(s, r.updated, OnEvent, 10, hall->startUtc + 60, zone).notices.size(), 0);

        // Vorlauf 0: genau eine Meldung zum Beginn
        r = ReminderPlanner::due(s, marked, OnEvent, 0, hall->startUtc + 30, zone);
        QCOMPARE(r.notices.size(), 1);
        QCOMPARE(r.notices.at(0).summary, QStringLiteral("Now: ") + hall->title);
        QCOMPARE(r.notices.at(0).body, QStringLiteral("access"));

        // Zu spät aufgewacht: keine Startmeldung mehr
        QCOMPARE(ReminderPlanner::due(s, marked, Remote, 10, hall->startUtc + 20 * 60, zone).notices.size(), 0);

        // DO_NOT_RECORD: kein Stream, also keine Startmeldung, Raum in der Vorwarnung
        const Session *dnr = byGuid(s, "e-dnr");
        QHash<QString, SeenState> m2;
        m2.insert("e-dnr", SeenState());
        r = ReminderPlanner::due(s, m2, Remote, 10, dnr->startUtc - 60, zone);
        QCOMPARE(r.notices.size(), 1);
        QCOMPARE(r.notices.at(0).body, QStringLiteral("access"));
        QVERIFY(!r.notices.at(0).openLive);
        QCOMPARE(ReminderPlanner::due(s, r.updated, Remote, 10, dnr->startUtc + 60, zone).notices.size(), 0);

        // Ausgefallen: keine Erinnerung
        QHash<QString, SeenState> m3;
        m3.insert("e-canceled", SeenState());
        QCOMPARE(ReminderPlanner::due(s, m3, All, 10, byGuid(s, "e-canceled")->startUtc - 60, zone).notices.size(), 0);
    }

    // Eingelesen ohne Fahrplaneintrag (ADR-015): nie eine Meldung, auch nicht beim Auftauchen
    void importedSessionStaysQuiet()
    {
        const Schedule s = load();
        const QTimeZone zone("Europe/Berlin");
        const Session *hall = byGuid(s, "e-hall");
        const qint64 before = hall->startUtc - 3600;
        SeenState imported;
        imported.title = QStringLiteral("Aus der Datei");
        imported.state = QStringLiteral("IMPORTED");
        for (qint64 start : { hall->startUtc, hall->startUtc - 3600, qint64(-1) }) {
            imported.startUtc = start;
            // fehlt im Fahrplan: still, Stand bleibt
            auto r = ChangeDetector::compare("e-hall", nullptr, imported, s, OnEvent, before, zone);
            QVERIFY(!r.hasNotice);
            QCOMPARE(r.next.state, QStringLiteral("IMPORTED"));
            // taucht auf: still, Stand aus dem Fahrplan
            r = ChangeDetector::compare("e-hall", hall, imported, s, OnEvent, before, zone);
            QVERIFY(!r.hasNotice);
            QCOMPARE(r.next.startUtc, hall->startUtc);
            QCOMPARE(r.next.title, hall->title);
            QVERIFY(r.next.state != QLatin1String("IMPORTED"));
        }
    }

    void changeDetector()
    {
        const Schedule s = load();
        const QTimeZone zone("Europe/Berlin");
        const Session *hall = byGuid(s, "e-hall");
        const qint64 before = hall->startUtc - 3600;

        // Ohne Vergleichsstand: still anlegen
        auto r = ChangeDetector::compare("e-hall", hall, SeenState(), s, All, before, zone);
        QVERIFY(!r.hasNotice);
        QCOMPARE(r.next.startUtc, hall->startUtc);
        QCOMPARE(r.next.roomGuid, QStringLiteral("r-hall"));
        const SeenState base = r.next;
        QVERIFY(!ChangeDetector::compare("e-hall", hall, base, s, All, before, zone).hasNotice);

        // Zeit: ab 5 min
        SeenState old = base;
        old.startUtc = hall->startUtc - 30 * 60;
        r = ChangeDetector::compare("e-hall", hall, old, s, All, before, zone);
        QVERIFY(r.hasNotice);
        QCOMPARE(r.notice.summary, hall->title);
        QCOMPARE(r.notice.body, QStringLiteral("New time: 10:30 → 11:00"));
        old.startUtc = hall->startUtc - 4 * 60;
        QVERIFY(!ChangeDetector::compare("e-hall", hall, old, s, All, before, zone).hasNotice);

        // Raum: nur im Modus On Event, Stand trotzdem fortgeschrieben
        old = base;
        old.roomGuid = "r-notrec";
        r = ChangeDetector::compare("e-hall", hall, old, s, All, before, zone);
        QVERIFY(!r.hasNotice);
        QCOMPARE(r.next.roomGuid, QStringLiteral("r-hall"));
        QVERIFY(!ChangeDetector::compare("e-hall", hall, old, s, Remote, before, zone).hasNotice);
        r = ChangeDetector::compare("e-hall", hall, old, s, OnEvent, before, zone);
        QVERIFY(r.hasNotice);
        QCOMPARE(r.notice.body, QStringLiteral("New room: Workshop 1 → access"));
        old.roomGuid.clear(); // vorher room: null
        QCOMPARE(ChangeDetector::compare("e-hall", hall, old, s, OnEvent, before, zone).notice.body,
                 QStringLiteral("Room: access"));

        // Zeit und Raum zusammen: eine Meldung
        old.startUtc = hall->startUtc - 30 * 60;
        r = ChangeDetector::compare("e-hall", hall, old, s, OnEvent, before, zone);
        QCOMPARE(r.notice.body, QStringLiteral("New time: 10:30 → 11:00\nRoom: access"));

        // Vorbei: keine Meldung
        old = base;
        old.startUtc = hall->startUtc - 30 * 60;
        QVERIFY(!ChangeDetector::compare("e-hall", hall, old, s, All, hall->endUtc + 1, zone).hasNotice);

        // Ausfall
        const Session *canceled = byGuid(s, "e-canceled");
        SeenState c = ChangeDetector::compare("e-canceled", canceled, SeenState(), s, All, before, zone).next;
        c.state.clear();
        r = ChangeDetector::compare("e-canceled", canceled, c, s, All, before, zone);
        QVERIFY(r.hasNotice);
        QCOMPARE(r.notice.summary, QStringLiteral("Cancelled: ") + canceled->title);
        QVERIFY(!ChangeDetector::compare("e-canceled", canceled, r.next, s, All, before, zone).hasNotice);

        // (moved event)
        Session movedSession = *hall;
        movedSession.title = QStringLiteral("(moved event) ") + hall->title;
        r = ChangeDetector::compare("e-hall", &movedSession, base, s, All, before, zone);
        QVERIFY(r.hasNotice);
        QCOMPARE(r.notice.summary, QStringLiteral("Moved: ") + hall->title);
        QVERIFY(r.notice.targetGuid.isEmpty());   // kein Ziel bekannt
        // Ziel per Slug gefunden: Meldung nennt die neue Session, Antippen öffnet sie
        Schedule withSlug = s;
        QString day2Title;
        for (Session &x : withSlug.sessions) {
            if (x.guid == QLatin1String("e-day2")) {
                x.slug = QStringLiteral("zweiter-tag");
                day2Title = x.title;
            }
        }
        movedSession.movedToSlug = QStringLiteral("zweiter-tag");
        r = ChangeDetector::compare("e-hall", &movedSession, base, withSlug, All, before, zone);
        QCOMPARE(r.notice.targetGuid, QStringLiteral("e-day2"));
        QVERIFY(r.notice.body.contains(day2Title));

        // Verschwunden: erst beim zweiten fehlenden Abruf, dann nie wieder
        r = ChangeDetector::compare("e-hall", nullptr, base, s, All, before, zone);
        QVERIFY(!r.hasNotice);
        QCOMPARE(r.next.missingCount, 1);
        r = ChangeDetector::compare("e-hall", nullptr, r.next, s, All, before, zone);
        QVERIFY(r.hasNotice);
        QCOMPARE(r.notice.summary, QStringLiteral("No longer in the schedule"));
        QCOMPARE(r.notice.body, hall->title);
        QCOMPARE(r.next.state, QStringLiteral("REMOVED"));
        QVERIFY(!ChangeDetector::compare("e-hall", nullptr, r.next, s, All, before, zone).hasNotice);
        // Taucht wieder auf: Zustand zurück, keine Meldung
        r = ChangeDetector::compare("e-hall", hall, r.next, s, All, before, zone);
        QVERIFY(!r.hasNotice);
        QCOMPARE(r.next.missingCount, 0);
        QVERIFY(r.next.state.isEmpty());
    }

    // Optional: CHAOSFISH_REAL_SCHEDULE_OLD und CHAOSFISH_REAL_SCHEDULE: alle Sessions als markiert
    void realChangesIfAvailable()
    {
        const QByteArray oldPath = qgetenv("CHAOSFISH_REAL_SCHEDULE_OLD");
        const QByteArray newPath = qgetenv("CHAOSFISH_REAL_SCHEDULE");
        if (oldPath.isEmpty() || newPath.isEmpty())
            QSKIP("CHAOSFISH_REAL_SCHEDULE_OLD/CHAOSFISH_REAL_SCHEDULE nicht gesetzt");
        auto read = [](const QByteArray &p) {
            QFile f(QString::fromLocal8Bit(p));
            f.open(QIODevice::ReadOnly);
            Schedule s;
            QString err;
            ScheduleParser::parseV2(f.readAll(), &s, &err);
            return s;
        };
        const Schedule a = read(oldPath);
        const Schedule b = read(newPath);
        const QTimeZone zone("Europe/Berlin");
        QHash<QString, const Session *> now;
        for (const Session &x : b.sessions)
            now.insert(x.guid, &x);
        int all = 0, onEvent = 0, removedFirst = 0;
        for (const Session &x : a.sessions) {
            SeenState seen = ChangeDetector::compare(x.guid, &x, SeenState(), a, All, 0, zone).next;
            const Session *cur = now.value(x.guid);
            auto r1 = ChangeDetector::compare(x.guid, cur, seen, b, All, 0, zone);
            auto r2 = ChangeDetector::compare(x.guid, cur, seen, b, OnEvent, 0, zone);
            all += r1.hasNotice ? 1 : 0;
            onEvent += r2.hasNotice ? 1 : 0;
            removedFirst += (!cur && r1.next.missingCount == 1) ? 1 : 0;
        }
        qInfo("Änderungsmeldungen: Alle %d, On Event %d, fehlend (1. Abruf) %d", all, onEvent, removedFirst);
        int moved = 0, movedFound = 0;
        for (const Session &x : b.sessions) {
            if (x.title.contains(QLatin1String("(moved event)"))) {
                ++moved;
                movedFound += b.sessionBySlug(x.movedToSlug) ? 1 : 0;
            }
        }
        qInfo("moved event: %d, davon neue Session gefunden: %d", moved, movedFound);
        QVERIFY(onEvent >= all);
    }

    void watchlistGhosts()
    {
        ScheduleModel w(true);
        w.setSchedule(load());
        Session ghost;
        ghost.guid = QStringLiteral("weg");
        ghost.title = QStringLiteral("Verschwunden");
        ghost.startUtc = 1798365600;
        ghost.endUtc = ghost.startUtc;
        ghost.state = QStringLiteral("REMOVED");
        Session present = ghost;
        present.guid = QStringLiteral("e-hall"); // steht noch im Fahrplan: kein Geist
        w.setGhosts(QVector<Session>() << ghost << present);
        w.setMarked(QStringLiteral("weg"), true);
        w.setMarked(QStringLiteral("e-hall"), true);
        QCOMPARE(w.rowCount(), 2);
        const int row = w.rowForGuid(QStringLiteral("weg"));
        QVERIFY(row >= 0);
        QCOMPARE(w.data(w.index(row), ScheduleModel::StateRole).toString(), QStringLiteral("REMOVED"));
        QVERIFY(w.data(w.index(w.rowForGuid("e-hall")), ScheduleModel::StateRole).toString().isEmpty());
        // Neuer Fahrplan: Geister bleiben, ohne sich zu verdoppeln
        w.setSchedule(load());
        QCOMPARE(w.rowCount(), 2);
        w.setGhosts(QVector<Session>());
        QCOMPARE(w.rowCount(), 1);
        // Der Fahrplan selbst zeigt keine Geister
        ScheduleModel s;
        s.setGhosts(QVector<Session>() << ghost);
        s.setSchedule(load());
        QCOMPARE(s.rowForGuid(QStringLiteral("weg")), -1);
    }

    void progressRules()
    {
        ProgressEntry e;
        QCOMPARE(Progress::state(e), Progress::Unwatched);
        e = Progress::update(e, 20 * 1000, 60 * 60 * 1000, 100);
        QCOMPARE(Progress::state(e), Progress::Unwatched);        // unter 30 s
        QCOMPARE(Progress::resumePosition(e), qint64(0));
        e = Progress::update(e, 30 * 60 * 1000, 0, 200);          // Dauer bleibt bekannt
        QCOMPARE(Progress::state(e), Progress::InProgress);
        QCOMPARE(e.durationMs, qint64(60 * 60 * 1000));
        QCOMPARE(Progress::resumePosition(e), qint64(30 * 60 * 1000 - 5000));
        QCOMPARE(Progress::fraction(e), 0.5);
        QCOMPARE(Progress::remainingMinutes(e), 30);
        e = Progress::update(e, 3510 * 1000, 0, 300);             // 97,5 %
        QCOMPARE(Progress::state(e), Progress::Watched);
        QCOMPARE(e.watchedAt, qint64(300));
        QCOMPARE(Progress::fraction(e), 1.0);
        QCOMPARE(Progress::remainingMinutes(e), 0);
        QCOMPARE(Progress::resumePosition(e), qint64(0));
        e = Progress::update(e, 1000, 0, 400);                    // erneut gestartet, unter 30 s
        QCOMPARE(e.watchedAt, qint64(300));
        QCOMPARE(Progress::state(e), Progress::Watched);
        e = Progress::update(e, 20 * 60 * 1000, 0, 500);          // erneut angesehen: Stelle zählt wieder
        QCOMPARE(Progress::state(e), Progress::InProgress);
        QCOMPARE(e.watchedAt, qint64(300));                       // Vermerk bleibt
        QCOMPARE(Progress::resumePosition(e), qint64(20 * 60 * 1000 - 5000));
        QCOMPARE(Progress::remainingMinutes(e), 40);
        e = Progress::update(e, 60 * 60 * 1000, 0, 600);          // wieder bis zum Ende
        QCOMPARE(Progress::state(e), Progress::Watched);
        QCOMPARE(Progress::resumePosition(e), qint64(0));

        // Eingestellte Schwelle 90 %: erneutes Ansehen endet schon bei 92 %, nicht erst bei 97,5 %
        ProgressEntry again;
        again.durationMs = 1000 * 1000;
        again.watchedAt = 50;
        again = Progress::update(again, 920 * 1000, 0, 700, 90.0);
        QCOMPARE(Progress::state(again, 90.0), Progress::Watched);
        QCOMPARE(Progress::fraction(again, 90.0), 1.0);
        QCOMPARE(Progress::resumePosition(again, 90.0), qint64(0));
        QCOMPARE(Progress::remainingMinutes(again, 90.0), 0);
        QCOMPARE(Progress::state(again), Progress::InProgress);   // mit 97,5 % noch nicht am Ende
        again = Progress::update(again, 850 * 1000, 0, 800, 90.0);
        QCOMPARE(Progress::state(again, 90.0), Progress::InProgress);
        // Erstes Ansehen bis 92 % bei Schwelle 90: gesehen, nicht „angefangen“
        ProgressEntry first = Progress::update(ProgressEntry(), 920 * 1000, 1000 * 1000, 900, 90.0);
        QCOMPARE(Progress::state(first, 90.0), Progress::Watched);

        // Das Model folgt der Schwelle
        {
            ScheduleModel wl(true);
            wl.setSchedule(load());
            QSet<QString> marked;
            marked << QStringLiteral("e-hall");
            wl.setMarkedGuids(marked);
            QHash<QString, ProgressEntry> all;
            all.insert(QStringLiteral("e-hall"), first);
            wl.setProgress(all);
            const QModelIndex w = wl.index(wl.rowForGuid("e-hall"));
            QVERIFY(!wl.data(w, ScheduleModel::WatchedRole).toBool());   // Standard 97,5 %
            wl.setWatchedThreshold(90.0);
            QVERIFY(wl.data(wl.index(wl.rowForGuid("e-hall")), ScheduleModel::WatchedRole).toBool());
            QCOMPARE(wl.data(wl.index(wl.rowForGuid("e-hall")), ScheduleModel::WatchSectionRole).toString(),
                     ScheduleModel::watchSectionName(ScheduleModel::Watched));
        }

        ScheduleModel m;
        m.setSchedule(load());
        ProgressEntry half;
        half.positionMs = 600 * 1000;
        half.durationMs = 1200 * 1000;
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        m.updateProgress(QStringLiteral("e-hall"), half);
        QCOMPARE(changed.count(), 1);
        const QModelIndex i = m.index(m.rowForGuid("e-hall"));
        QCOMPARE(m.data(i, ScheduleModel::ProgressRole).toDouble(), 0.5);
        QCOMPARE(m.data(i, ScheduleModel::RemainingMinutesRole).toInt(), 10);
        QCOMPARE(m.data(i, ScheduleModel::ResumeMsRole).toDouble(), 595.0 * 1000);
        QVERIFY(!m.data(i, ScheduleModel::WatchedRole).toBool());
    }

    void recordingSummary()
    {
        ScheduleModel w(true);
        w.setSchedule(load());
        w.setMarked(QStringLiteral("e-hall"), true);   // 10:00–11:30? Dauer aus dem Fahrplan
        w.setMarked(QStringLiteral("e-day2"), true);
        w.setMarked(QStringLiteral("e-sos"), true);    // ohne Aufzeichnung: zählt nicht
        QCOMPARE(w.recordingSummary().value("count").toInt(), 0);
        QHash<QString, QString> links;
        links.insert(QStringLiteral("e-hall"), QStringLiteral("https://media.ccc.de/v/a"));
        links.insert(QStringLiteral("e-day2"), QStringLiteral("https://media.ccc.de/v/b"));
        QSignalSpy spy(&w, &ScheduleModel::recordingSummaryChanged);
        w.setRecordings(links);
        QVERIFY(spy.count() >= 1);
        QVariantMap s = w.recordingSummary();
        QCOMPARE(s.value("count").toInt(), 2);
        QCOMPARE(s.value("fraction").toDouble(), 0.0);
        ProgressEntry seen;
        seen.positionMs = 100;
        seen.durationMs = 1800 * 1000;
        seen.watchedAt = 1;
        ProgressEntry half;
        half.positionMs = 900 * 1000;
        half.durationMs = 1800 * 1000;
        w.setProgress(QHash<QString, ProgressEntry>{{QStringLiteral("e-hall"), seen}, {QStringLiteral("e-day2"), half}});
        s = w.recordingSummary();
        QCOMPARE(s.value("watchedCount").toInt(), 1);
        QCOMPARE(s.value("fraction").toDouble(), 0.75);
        QCOMPARE(s.value("remainingMinutes").toInt(), 15);
        w.setMarked(QStringLiteral("e-hall"), false);
        QCOMPARE(w.recordingSummary().value("count").toInt(), 1);
    }

    void watchlistSectionsAndCover()
    {
        ScheduleModel w(true);
        w.setSchedule(load());
        const QStringList marked = {"e-ws", "e-sos", "e-day2", "e-hall", "e-dnr", "e-canceled"};
        for (const QString &g : marked)
            w.setMarked(g, true);
        QHash<QString, QString> links;
        links.insert(QStringLiteral("e-hall"), QStringLiteral("https://media.ccc.de/v/a"));
        w.setRecordings(links);
        ProgressEntry started;
        started.positionMs = 60 * 1000;
        started.durationMs = 1800 * 1000;
        w.setProgress(QHash<QString, ProgressEntry>{{QStringLiteral("e-hall"), started}});
        w.setNow(double(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T12:30:00+01:00"))));

        auto order = [&w]() {
            QStringList out;
            for (int r = 0; r < w.rowCount(); ++r)
                out << w.guidAt(r) + QLatin1Char(':') + w.data(w.index(r), ScheduleModel::WatchSectionRole).toString();
            return out;
        };
        QCOMPARE(order(), QStringList({"e-ws:Running now", "e-sos:Coming up", "e-canceled:Coming up",
                                       "e-day2:Coming up", "e-hall:Continue watching",
                                       "e-dnr:Over, not recorded"}));

        // Cover: laufend zuerst, Ausfälle nicht
        const QVariantList cover = w.coverItems(w.now(), 3);
        QCOMPARE(cover.size(), 3);
        QCOMPARE(cover.at(0).toMap().value("guid").toString(), QStringLiteral("e-ws"));
        QVERIFY(cover.at(0).toMap().value("running").toBool());
        QCOMPARE(cover.at(1).toMap().value("guid").toString(), QStringLiteral("e-sos"));
        QCOMPARE(cover.at(2).toMap().value("guid").toString(), QStringLiteral("e-day2"));

        // Zeit vergeht: e-sos läuft, e-ws ist vorbei; die Liste sortiert sich neu
        QSignalSpy reset(&w, &QAbstractItemModel::modelReset);
        w.setNow(double(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T14:30:00+01:00"))));
        QCOMPARE(reset.count(), 1);
        QCOMPARE(w.guidAt(0), QStringLiteral("e-sos"));

        // Nur der Bereich wechselt, die Reihenfolge nicht: trotzdem neu aufbauen (Abschnittskopf)
        ScheduleModel two(true);
        two.setSchedule(load());
        two.setMarked(QStringLiteral("e-sos"), true);
        two.setMarked(QStringLiteral("e-day2"), true);
        two.setNow(double(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T13:59:00+01:00"))));
        QSignalSpy twoReset(&two, &QAbstractItemModel::modelReset);
        two.setNow(double(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T14:30:00+01:00"))));
        QCOMPARE(twoReset.count(), 1);
        two.setNow(double(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T14:31:00+01:00"))));
        QCOMPARE(twoReset.count(), 1);   // nichts geändert: kein Reset

        // Erster Fortschritt bei der einzigen Aufzeichnung: Bereit zum Ansehen → Weiterschauen
        ScheduleModel one(true);
        one.setSchedule(load());
        one.setMarked(QStringLiteral("e-hall"), true);
        one.setRecordings(links);
        QCOMPARE(one.data(one.index(0), ScheduleModel::WatchSectionRole).toString(), QStringLiteral("Ready to watch"));
        QSignalSpy oneReset(&one, &QAbstractItemModel::modelReset);
        one.updateProgress(QStringLiteral("e-hall"), started);
        QCOMPARE(oneReset.count(), 1);
        one.updateProgress(QStringLiteral("e-hall"), started);   // gleicher Bereich: kein Reset
        QCOMPARE(oneReset.count(), 1);

        // Gesehen wandert ans Ende
        ProgressEntry seen = started;
        seen.positionMs = seen.durationMs;   // bis zum Ende gesehen
        seen.watchedAt = 1;
        w.updateProgress(QStringLiteral("e-hall"), seen);
        QCOMPARE(w.guidAt(w.rowCount() - 1), QStringLiteral("e-hall"));
        QCOMPARE(w.data(w.index(w.rowCount() - 1), ScheduleModel::WatchSectionRole).toString(), QStringLiteral("Watched"));
    }

    void movedTargetFromDescription()
    {
        QFile f(QStringLiteral(FIXTURE_DIR "/schedule2-moved.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray json = f.readAll();
        Schedule s;
        QString err;
        QVERIFY2(ScheduleParser::parseV2(json, &s, &err), qPrintable(err));
        QCOMPARE(s.sessions.at(0).movedToSlug, QStringLiteral("neues-treffen"));
        QVERIFY(s.sessions.at(1).movedToSlug.isEmpty());   // nur bei „(moved event)“
        QCOMPARE(s.sessionBySlug(QStringLiteral("neues-treffen"))->guid, QStringLiteral("new"));
        ScheduleModel m;
        m.setSchedule(s);
        QCOMPARE(m.sessionDetails(QStringLiteral("old")).value("movedToGuid").toString(), QStringLiteral("new"));
    }

    void translationChoice()
    {
        QCOMPARE(Languages::toShort("deu"), QStringLiteral("de"));
        QCOMPARE(Languages::toShort("eng"), QStringLiteral("en"));
        QVERIFY(!Languages::wantsTranslation(QString(), {"de"}));            // Original gewünscht
        QVERIFY(Languages::wantsTranslation("eng", {"de"}));                // deutsche Session, Englisch gewünscht
        QVERIFY(!Languages::wantsTranslation("eng", {"en"}));
        QVERIFY(!Languages::wantsTranslation("eng", {"de", " en"}));        // zweisprachig: Original reicht
        QVERIFY(!Languages::wantsTranslation("deu", {}));                   // Sprache unbekannt
        QVERIFY(Languages::wantsTranslation("deu", {"en"}));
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
        QCOMPARE(tracks.last().toMap().value("name").toString(), QStringLiteral("No track"));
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

        // Ganztägiger Workshop ab 08:00 darf „Jetzt“ nicht an den Morgen heften
        Schedule s = load();
        Session longOne = s.sessions.first();
        longOne.guid = QStringLiteral("e-long");
        longOne.startUtc = ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T08:00:00+01:00"));
        longOne.endUtc = ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T22:00:00+01:00"));
        s.sessions.append(longOne);
        ScheduleModel withLong;
        withLong.setSchedule(s);
        const qint64 at1230 = ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T12:30:00+01:00"));
        QCOMPARE(withLong.data(withLong.index(withLong.rowForTime(at1230)), ScheduleModel::StartTimeRole).toString(),
                 QStringLiteral("12:00"));
        // Nach allen anderen Sessions des Tages bleibt nur der Workshop
        const qint64 at2130 = ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T21:30:00+01:00"));
        const int lastRow = withLong.rowForTime(at2130);
        QVERIFY(lastRow >= 0);
    }

    void nowGuidMarksJumpTarget()
    {
        ScheduleModel m;
        m.setSchedule(load());
        const qint64 at1230 = ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-27T12:30:00+01:00"));
        const QString guid = m.nowGuid(at1230);
        QCOMPARE(guid, m.guidAt(m.rowForTime(at1230)));
        QVERIFY(!guid.isEmpty());
        // Nach dem Congress und vor dem ersten Tag: keine Marke
        QCOMPARE(m.nowGuid(ScheduleParser::parseIsoUtc(QStringLiteral("2027-01-05T12:00:00Z"))), QString());
        QCOMPARE(m.nowGuid(ScheduleParser::parseIsoUtc(QStringLiteral("2026-12-01T12:00:00Z"))), QString());
        // Ein anderer Tag gewählt: keine Marke
        if (m.days().size() > 1) {
            m.setDayIndex(2);
            QCOMPARE(m.nowGuid(at1230), QString());
        }
        // Watchlist: keine Marke
        ScheduleModel w(true);
        w.setSchedule(load());
        w.setMarked(guid, true);
        QCOMPARE(w.nowGuid(at1230), QString());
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
    // Optional: Seite „Aufzeichnungen“ mit echten Daten, z. B.
    // CHAOSFISH_REAL_SCHEDULE=<schedule.v2.json> CHAOSFISH_REAL_VOCTOWEB=<conferences/40c3> ./tst_core
    void realRecordingListIfAvailable()
    {
        const QByteArray schedulePath = qgetenv("CHAOSFISH_REAL_SCHEDULE");
        const QByteArray voctowebPath = qgetenv("CHAOSFISH_REAL_VOCTOWEB");
        if (schedulePath.isEmpty() || voctowebPath.isEmpty())
            QSKIP("CHAOSFISH_REAL_SCHEDULE oder CHAOSFISH_REAL_VOCTOWEB nicht gesetzt");
        QFile sf(QString::fromLocal8Bit(schedulePath));
        QFile vf(QString::fromLocal8Bit(voctowebPath));
        QVERIFY(sf.open(QIODevice::ReadOnly));
        QVERIFY(vf.open(QIODevice::ReadOnly));
        Schedule s;
        QString err;
        QVERIFY2(ScheduleParser::parseV2(sf.readAll(), &s, &err), qPrintable(err));
        QHash<QString, QString> links;
        QHash<QString, int> views;
        QVERIFY2(VoctowebParser::parseConference(vf.readAll(), &links, &err, &views), qPrintable(err));

        ScheduleModel source;
        source.setSchedule(s);
        RecordingListModel list;
        list.setSourceModel(&source);
        source.setViewCounts(views);
        source.setRecordings(links);
        qInfo("%d Aufzeichnungen bei media.ccc.de, %d in der Liste", links.size(), list.rowCount());
        for (int row = 0; row < qMin(3, list.rowCount()); ++row)
            qInfo("  %d  %s", list.index(row, 0).data(ScheduleModel::ViewCountRole).toInt(),
                  qPrintable(list.index(row, 0).data(ScheduleModel::TitleRole).toString()));
        QVERIFY(list.rowCount() > 0);
        for (int row = 1; row < list.rowCount(); ++row)
            QVERIFY(list.index(row - 1, 0).data(ScheduleModel::ViewCountRole).toInt()
                    >= list.index(row, 0).data(ScheduleModel::ViewCountRole).toInt());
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
