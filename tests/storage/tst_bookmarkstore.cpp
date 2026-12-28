// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarkstore.h"

#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

class TestBookmarkStore : public QObject
{
    Q_OBJECT

private slots:
    // Sicherung (ADR-010): Export aus einem Gerät, Import in ein anderes, Zusammenführen
    void backupExportImport()
    {
        QTemporaryDir dir;
        BookmarkStore source;
        QVERIFY(source.open(dir.filePath(QStringLiteral("a.sqlite"))));
        QVERIFY(source.setMarked(QStringLiteral("known"), true));
        QVERIFY(source.setMarked(QStringLiteral("gone"), true));
        source.saveProgress(QStringLiteral("known"), 600000, 1200000);
        source.saveProgress(QStringLiteral("other"), 1200000, 1200000);   // gesehen, nicht markiert
        const QVector<BackupEntry> exported = source.backupEntries();
        QCOMPARE(exported.size(), 3);

        BookmarkStore target;
        QVERIFY(target.open(dir.filePath(QStringLiteral("b.sqlite"))));
        target.saveProgress(QStringLiteral("other"), 60000, 1200000);     // lokal weniger weit, aber neuer
        QSignalSpy marked(&target, &BookmarkStore::markedChanged);
        QSignalSpy progress(&target, &BookmarkStore::progressChanged);

        QSet<QString> known;
        known << QStringLiteral("known") << QStringLiteral("other");
        const BookmarkStore::ImportResult r = target.importBackup(exported, known);
        QVERIFY2(r.ok, qPrintable(target.lastError()));
        QCOMPARE(r.newMarks, 1);
        QCOMPARE(r.skippedMarks, 1);          // "gone" steht nicht im Fahrplan
        QCOMPARE(marked.count(), 1);
        QVERIFY(target.isMarked(QStringLiteral("known")));
        QVERIFY(!target.isMarked(QStringLiteral("gone")));
        QCOMPARE(target.progress(QStringLiteral("known")).positionMs, qint64(600000));
        // "other": Zeitstempel gleich oder lokal neuer -> lokale Stelle bleibt, aber gesehen kommt dazu
        const ProgressEntry other = target.progress(QStringLiteral("other"));
        QVERIFY(other.watchedAt > 0);
        QCOMPARE(r.progressChanged, 2);
        QCOMPARE(progress.count(), 2);

        // Zweiter Import ändert nichts mehr
        const BookmarkStore::ImportResult again = target.importBackup(exported, known);
        QVERIFY(again.ok);
        QCOMPARE(again.newMarks, 0);
        QCOMPARE(again.progressChanged, 0);

        // Über JSON hin und zurück
        QVector<BackupEntry> parsed;
        QString err;
        QVERIFY(Backup::parse(Backup::toJson(target.backupEntries(), 1, QString()), &parsed, &err));
        QCOMPARE(parsed.size(), target.backupEntries().size());
    }

    void marksSurviveReopen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("test.sqlite"));
        {
            BookmarkStore store;
            QVERIFY2(store.open(path), qPrintable(store.lastError()));
            QCOMPARE(store.count(), 0);
            QSignalSpy spy(&store, &BookmarkStore::markedChanged);
            QVERIFY(store.toggle(QStringLiteral("a")));
            QVERIFY(store.setMarked(QStringLiteral("b"), true));
            QVERIFY(store.setMarked(QStringLiteral("b"), true)); // doppelt: keine zweite Meldung
            QCOMPARE(spy.count(), 2);
            QVERIFY(!store.toggle(QStringLiteral("a")));
            QCOMPARE(store.count(), 1);
        }
        BookmarkStore reopened;
        QVERIFY(reopened.open(path));
        QCOMPARE(reopened.all(), QSet<QString>() << QStringLiteral("b"));
        QVERIFY(reopened.isMarked(QStringLiteral("b")));
        QVERIFY(!reopened.isMarked(QStringLiteral("a")));
    }

    void twoStoresSideBySide()
    {
        QTemporaryDir dir;
        BookmarkStore one;
        BookmarkStore two;
        QVERIFY(one.open(dir.filePath(QStringLiteral("one.sqlite"))));
        QVERIFY(two.open(dir.filePath(QStringLiteral("two.sqlite"))));
        one.setMarked(QStringLiteral("x"), true);
        QVERIFY(!two.isMarked(QStringLiteral("x")));
    }

    void seenIsStoredForMarkedOnly()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("s.sqlite"));
        {
            BookmarkStore store;
            QVERIFY(store.open(path));
            BookmarkStore::Seen seen;
            seen.title = QStringLiteral("Titel");
            seen.roomGuid = QStringLiteral("r1");
            seen.startUtc = 1798365600;
            QVERIFY(!store.updateSeen(QStringLiteral("g"), seen)); // nicht markiert
            store.setMarked(QStringLiteral("g"), true);
            QVERIFY(store.updateSeen(QStringLiteral("g"), seen));
        }
        BookmarkStore store;
        QVERIFY(store.open(path));
        BookmarkStore::Seen read;
        QVERIFY(store.seen(QStringLiteral("g"), &read));
        QCOMPARE(read.title, QStringLiteral("Titel"));
        QCOMPARE(read.roomGuid, QStringLiteral("r1"));
        QCOMPARE(read.startUtc, qint64(1798365600));
        QVERIFY(read.state.isEmpty());
        QCOMPARE(read.remindedForUtc, qint64(-1));
    }

    void reminderStateAndMigration()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("m.sqlite"));
        {
            // Datenbank im Stand von Version 1 anlegen
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v1"));
            db.setDatabaseName(path);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE bookmark (guid TEXT PRIMARY KEY, marked_at INTEGER NOT NULL,"
                                          " seen_title TEXT, seen_room_guid TEXT, seen_start_utc INTEGER, seen_state TEXT,"
                                          " reminded_for_utc INTEGER, start_notified_for_utc INTEGER)")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO bookmark (guid, marked_at) VALUES ('alt', 1)")));
            QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 1")));
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v1"));

        BookmarkStore store;
        QVERIFY2(store.open(path), qPrintable(store.lastError()));
        QVERIFY(store.isMarked(QStringLiteral("alt")));
        BookmarkStore::Seen s;
        s.title = QStringLiteral("T");
        s.startUtc = 100;
        s.missingCount = 1;
        s.remindedForUtc = 100;
        QVERIFY(store.updateSeen(QStringLiteral("alt"), s));
        const QHash<QString, SeenState> all = store.states();
        QCOMPARE(all.size(), 1);
        QCOMPARE(all.value("alt").missingCount, 1);
        QCOMPARE(all.value("alt").remindedForUtc, qint64(100));
        QCOMPARE(all.value("alt").startNotifiedForUtc, qint64(-1));
    }

    void progressRoundTrip()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("p.sqlite"));
        {
            BookmarkStore store;
            QVERIFY(store.open(path));
            QSignalSpy spy(&store, &BookmarkStore::progressChanged);
            store.saveProgress(QStringLiteral("g"), 10 * 1000, 600 * 1000);   // unter 30 s: neu
            QCOMPARE(store.resumePosition(QStringLiteral("g")), 0.0);
            store.saveProgress(QStringLiteral("g"), 120 * 1000, 600 * 1000);
            QCOMPARE(store.resumePosition(QStringLiteral("g")), 115.0 * 1000);
            QCOMPARE(spy.count(), 2);
            QVERIFY(store.progress(QStringLiteral("g")).watchedAt == 0);
        }
        BookmarkStore store;
        QVERIFY(store.open(path));
        QCOMPARE(store.progressAll().value("g").positionMs, qint64(120 * 1000));
        store.saveProgress(QStringLiteral("g"), 590 * 1000, 600 * 1000);       // 98,3 %: gesehen
        QVERIFY(store.progress(QStringLiteral("g")).watchedAt > 0);
        store.saveProgress(QStringLiteral("g"), 200 * 1000, 600 * 1000);       // erneut ansehen
        QVERIFY(store.progress(QStringLiteral("g")).watchedAt > 0);            // Vermerk bleibt
        QCOMPARE(store.resumePosition(QStringLiteral("g")), 195.0 * 1000);     // Stelle zählt wieder
        store.setWatched(QStringLiteral("g"), true);                           // von Hand gesehen
        QCOMPARE(store.resumePosition(QStringLiteral("g")), 0.0);
        store.setWatched(QStringLiteral("g"), false);
        QVERIFY(store.progress(QStringLiteral("g")).watchedAt == 0);
        store.resetProgress(QStringLiteral("g"));
        QVERIFY(!store.progress(QStringLiteral("g")).isValid());
        store.setWatchedThreshold(50);
        QCOMPARE(store.watchedThreshold(), 80.0);
    }

    void emptyGuidIgnored()
    {
        QTemporaryDir dir;
        BookmarkStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("e.sqlite"))));
        QVERIFY(store.setMarked(QString(), true));
        QCOMPARE(store.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestBookmarkStore)
#include "tst_bookmarkstore.moc"
