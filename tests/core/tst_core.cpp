// SPDX-License-Identifier: GPL-3.0-or-later
#include "recordingstatus.h"
#include "schedulemodel.h"
#include "scheduleparser.h"

#include <QElapsedTimer>
#include <QFile>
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
        QCOMPARE(s.sessions.size(), 9);   // Event ohne guid ignoriert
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
    }

    // Akzeptanzkriterium 11.2.1
    void modelFiltersByMode()
    {
        ScheduleModel m;
        m.setSchedule(load());
        QCOMPARE(m.totalCount(), 8); // DELETED ausgeblendet
        QCOMPARE(m.rowCount(), 8);

        m.setMode(QStringLiteral("remote"));
        for (int i = 0; i < m.rowCount(); ++i)
            QVERIFY(m.statusAt(i) != No);
        QCOMPARE(m.rowCount(), 4); // hall, canceled, nofeat, unknownroom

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
        QCOMPARE(m.data(last, ScheduleModel::GuidRole).toString(), QStringLiteral("e-nofeat"));
        QCOMPARE(m.data(last, ScheduleModel::StartTimeRole).toString(), QStringLiteral("00:30"));
        QCOMPARE(m.data(last, ScheduleModel::RoomRole).toString(), QStringLiteral("Assembly X"));
    }

    void recordedGuidsOverrideStatus()
    {
        ScheduleModel m;
        m.setSchedule(load());
        m.setMode(QStringLiteral("remote"));
        const int before = m.rowCount();
        m.setRecordedGuids(QSet<QString>() << QStringLiteral("e-dnr"));
        QCOMPARE(m.rowCount(), before + 1);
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
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
