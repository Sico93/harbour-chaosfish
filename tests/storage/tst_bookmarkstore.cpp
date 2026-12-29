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
    // Schema 4 (ADR-015): bisherige Markierungen landen auf der Standardliste, nur einmal
    void migrationToLists()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("v3.sqlite"));
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v3"));
            db.setDatabaseName(path);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE bookmark (guid TEXT PRIMARY KEY, marked_at INTEGER NOT NULL,"
                                          " seen_title TEXT, seen_room_guid TEXT, seen_start_utc INTEGER, seen_state TEXT,"
                                          " reminded_for_utc INTEGER, start_notified_for_utc INTEGER,"
                                          " missing_count INTEGER NOT NULL DEFAULT 0)")));
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE progress (guid TEXT PRIMARY KEY, position_ms INTEGER NOT NULL DEFAULT 0,"
                                          " duration_ms INTEGER, watched_at INTEGER, last_watched_at INTEGER)")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO bookmark (guid, marked_at, seen_title) VALUES ('a', 100, 'A'), ('b', 200, 'B')")));
            QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 3")));
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v3"));
        for (int round = 0; round < 2; ++round) {
            BookmarkStore store;
            QVERIFY2(store.open(path), qPrintable(store.lastError()));
            QCOMPARE(store.lists().size(), 1);
            QCOMPARE(store.lists().at(0).name, QStringLiteral("Meine Watchlist"));
            QVERIFY(store.lists().at(0).isDefault);
            QCOMPARE(store.count(), 2);
            QVERIFY(store.isOnList(QStringLiteral("a"), store.defaultListId()));
            QCOMPARE(store.listCount(store.defaultListId()), 2);
            BookmarkStore::Seen seen;
            QVERIFY(store.seen(QStringLiteral("a"), &seen));
            QCOMPARE(seen.title, QStringLiteral("A"));   // Vergleichsstand bleibt
        }
    }

    // Markierung = auf mindestens einer Liste; Signal und bookmark-Zeile nur beim Wechsel
    void listsUnionAndSignals()
    {
        QTemporaryDir dir;
        BookmarkStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("l.sqlite"))));
        const QString standard = store.defaultListId();
        QVERIFY(!standard.isEmpty());
        const QString hw = store.createList(QStringLiteral(" Hardware "));
        QVERIFY(!hw.isEmpty());
        QCOMPARE(store.listName(hw), QStringLiteral("Hardware"));
        QVERIFY(store.createList(QStringLiteral("  ")).isEmpty());
        QSignalSpy marked(&store, &BookmarkStore::markedChanged);
        QSignalSpy lists(&store, &BookmarkStore::listsChanged);

        const QString g = QStringLiteral("g");
        QVERIFY(store.setOnList(g, standard, true));
        QVERIFY(store.setOnList(g, hw, true));
        QCOMPARE(marked.count(), 1);
        QCOMPARE(lists.count(), 2);
        QCOMPARE(store.count(), 1);
        QCOMPARE(store.listsOf(g), QStringList() << standard << hw);
        BookmarkStore::Seen seen;
        seen.title = QStringLiteral("G");
        QVERIFY(store.updateSeen(g, seen));

        // von einer der zwei Listen: bleibt markiert, Vergleichsstand bleibt
        QVERIFY(store.setOnList(g, standard, false));
        QCOMPARE(marked.count(), 1);
        QVERIFY(store.isMarked(g));
        BookmarkStore::Seen kept;
        QVERIFY(store.seen(g, &kept));
        QCOMPARE(kept.title, QStringLiteral("G"));
        // von der letzten: nicht mehr markiert
        QVERIFY(store.setOnList(g, hw, false));
        QCOMPARE(marked.count(), 2);
        QCOMPARE(marked.last().at(1).toBool(), false);
        QVERIFY(!store.seen(g, &kept));

        // setMarked: true = Standardliste, false = von allen
        QVERIFY(store.setMarked(g, true));
        QVERIFY(store.isOnList(g, standard));
        QVERIFY(store.setOnList(g, hw, true));
        QVERIFY(store.setMarked(g, false));
        QVERIFY(store.listsOf(g).isEmpty());
        QVERIFY(!store.isMarked(g));

        // Standardliste lässt sich nicht löschen; andere Liste löschen nimmt nur ihre eigenen
        QVERIFY(!store.deleteList(standard));
        QVERIFY(store.setOnList(QStringLiteral("both"), standard, true));
        QVERIFY(store.setOnList(QStringLiteral("both"), hw, true));
        QVERIFY(store.setOnList(QStringLiteral("only"), hw, true));
        marked.clear();
        QVERIFY(store.deleteList(hw));
        QCOMPARE(marked.count(), 1);
        QCOMPARE(marked.at(0).at(0).toString(), QStringLiteral("only"));
        QVERIFY(store.isMarked(QStringLiteral("both")));
        QCOMPARE(store.lists().size(), 1);

        // Standard wechseln
        const QString other = store.createList(QStringLiteral("Andere"));
        QVERIFY(store.setDefaultList(other));
        QCOMPARE(store.defaultListId(), other);
        QVERIFY(store.deleteList(standard));
        QVERIFY(!store.isMarked(QStringLiteral("both")));

        // Nach dem Neuöffnen gleich
        const QString path = dir.filePath(QStringLiteral("l.sqlite"));
        QVERIFY(store.setOnList(QStringLiteral("x"), other, true));
        BookmarkStore reopened;
        QVERIFY(reopened.open(path));
        QCOMPARE(reopened.defaultListId(), other);
        QVERIFY(reopened.isMarked(QStringLiteral("x")));
        QCOMPARE(reopened.lists().size(), 1);
    }

    // Stern (ADR-015)
    void starTapRules()
    {
        QTemporaryDir dir;
        BookmarkStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("s.sqlite"))));
        const QString standard = store.defaultListId();
        const QString hw = store.createList(QStringLiteral("Hardware"));
        const QString g = QStringLiteral("g");
        QCOMPARE(store.starTapped(g), QStringLiteral("added"));
        QVERIFY(store.isOnList(g, standard));
        QCOMPARE(store.starTapped(g), QStringLiteral("removed"));
        QVERIFY(!store.isMarked(g));
        // auf beiden: von der Standardliste, dann Auswahl
        store.setOnList(g, standard, true);
        store.setOnList(g, hw, true);
        QCOMPARE(store.starTapped(g), QStringLiteral("choose"));
        QVERIFY(!store.isOnList(g, standard));
        QVERIFY(store.isOnList(g, hw));
        // nur auf einer anderen: gleich Auswahl, nichts geändert
        QCOMPARE(store.starTapped(g), QStringLiteral("choose"));
        QVERIFY(store.isOnList(g, hw));
    }

    // Austausch (ADR-015): Liste teilen, einlesen mit Zusammenführen, Ersetzen, Kopie
    void exchangeExportImport()
    {
        QTemporaryDir dir;
        BookmarkStore source;
        QVERIFY(source.open(dir.filePath(QStringLiteral("a.sqlite"))));
        const QString hw = source.createList(QStringLiteral("Hardware"));
        QVERIFY(source.setOnList(QStringLiteral("known"), hw, true));
        QVERIFY(source.setOnList(QStringLiteral("foreign"), hw, true));
        BookmarkStore::Seen fs;
        fs.title = QStringLiteral("Fremde Session");
        fs.startUtc = 1798362000;
        QVERIFY(source.updateSeen(QStringLiteral("foreign"), fs));
        QVERIFY(source.setMarked(QStringLiteral("private"), true));   // Standardliste, nicht exportiert
        source.saveProgress(QStringLiteral("known"), 600000, 1200000);

        const ExchangeFile noProgress = source.exportLists(QStringList() << hw, false, QStringLiteral("40c3"));
        QCOMPARE(noProgress.lists.size(), 1);
        QCOMPARE(noProgress.sessions.size(), 2);
        QCOMPARE(noProgress.progressCount(), 0);
        const ExchangeFile file = source.exportLists(QStringList() << hw, true, QStringLiteral("40c3"));
        QCOMPARE(file.progressCount(), 1);
        QCOMPARE(file.session(QStringLiteral("foreign"))->title, QStringLiteral("Fremde Session"));
        QCOMPARE(file.session(QStringLiteral("known"))->conference, QStringLiteral("40c3"));

        BookmarkStore target;
        QVERIFY(target.open(dir.filePath(QStringLiteral("b.sqlite"))));
        target.saveProgress(QStringLiteral("known"), 60000, 1200000);   // lokal weniger weit
        QSignalSpy marked(&target, &BookmarkStore::markedChanged);
        BookmarkStore::ImportOptions opt;
        opt.knownGuids << QStringLiteral("known");
        BookmarkStore::ImportResult r = target.importExchange(file, opt);
        QVERIFY2(r.ok, qPrintable(target.lastError()));
        QCOMPARE(r.newLists, 1);
        QCOMPARE(r.newMarks, 2);
        QCOMPARE(r.notInSchedule, 1);
        QCOMPARE(r.progressChanged, 1);
        QCOMPARE(marked.count(), 2);
        QCOMPARE(target.lists().size(), 2);
        QCOMPARE(target.listName(hw), QStringLiteral("Hardware"));   // gleiche id
        QCOMPARE(target.progress(QStringLiteral("known")).positionMs, qint64(600000));   // weitester Stand
        // nicht im Fahrplan: Vergleichsstand aus der Datei, gleich REMOVED (keine Meldung)
        BookmarkStore::Seen seen;
        QVERIFY(target.seen(QStringLiteral("foreign"), &seen));
        QCOMPARE(seen.title, QStringLiteral("Fremde Session"));
        QCOMPARE(seen.startUtc, qint64(1798362000));
        QCOMPARE(seen.state, QStringLiteral("REMOVED"));

        // Zweites Einlesen, Zusammenführen: nichts Neues
        r = target.importExchange(file, opt);
        QVERIFY(r.ok);
        QCOMPARE(r.newLists, 0);
        QCOMPARE(r.newMarks, 0);
        QCOMPARE(r.progressChanged, 0);

        // Ersetzen: lokal ergänzte Session fällt raus und verliert die Markierung
        QVERIFY(target.setOnList(QStringLiteral("extra"), hw, true));
        opt.listActions.insert(hw, BookmarkStore::Replace);
        r = target.importExchange(file, opt);
        QVERIFY(r.ok);
        QCOMPARE(r.lostMarks, 1);
        QVERIFY(!target.isMarked(QStringLiteral("extra")));
        QCOMPARE(target.listCount(hw), 2);

        // Kopie: neue Liste mit neuer id
        opt.listActions.insert(hw, BookmarkStore::Copy);
        r = target.importExchange(file, opt);
        QVERIFY(r.ok);
        QCOMPARE(r.newLists, 1);
        QCOMPARE(target.lists().size(), 3);
        QCOMPARE(target.lists().last().name, QStringLiteral("Hardware (Kopie)"));
        QVERIFY(target.lists().last().id != hw);
        QCOMPARE(target.listsOf(QStringLiteral("known")).size(), 2);
        QCOMPARE(target.count(), 2);   // Watchlist: jede Session einmal
    }

    void exchangeProgressModes()
    {
        QTemporaryDir dir;
        BookmarkStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("p.sqlite"))));
        store.saveProgress(QStringLiteral("a"), 900000, 1000000);   // lokal weiter
        store.saveProgress(QStringLiteral("b"), 100000, 1000000);   // lokal weniger weit
        store.saveProgress(QStringLiteral("seen"), 1000000, 1000000);
        QVERIFY(store.progress(QStringLiteral("seen")).watchedAt > 0);
        ExchangeFile f;
        f.kind = QString::fromLatin1(Exchange::KindList);
        auto add = [&f](const char *guid, qint64 pos) {
            ExchangeSession s;
            s.guid = QString::fromLatin1(guid);
            s.progress.positionMs = pos;
            s.progress.durationMs = 1000000;
            s.progress.lastWatchedAt = 5;
            f.sessions << s;
        };
        add("a", 200000);
        add("b", 500000);
        add("seen", 300000);
        BookmarkStore::ImportOptions opt;

        // Alle aus der Datei: auch zurück, gesehen bleibt
        opt.progressMode = BookmarkStore::FromFile;
        BookmarkStore::ImportResult r = store.importExchange(f, opt);
        QVERIFY(r.ok);
        QCOMPARE(store.progress(QStringLiteral("a")).positionMs, qint64(200000));
        QCOMPARE(store.progress(QStringLiteral("seen")).positionMs, qint64(300000));
        QVERIFY(store.progress(QStringLiteral("seen")).watchedAt > 0);

        // Einzeln: b aus der Datei, a bleibt lokal (auch wenn die Datei weiter wäre)
        store.saveProgress(QStringLiteral("a"), 100000, 1000000);
        store.saveProgress(QStringLiteral("b"), 100000, 1000000);
        opt.progressMode = BookmarkStore::Single;
        opt.takeFromFile = QSet<QString>() << QStringLiteral("b");
        r = store.importExchange(f, opt);
        QVERIFY(r.ok);
        QCOMPARE(store.progress(QStringLiteral("a")).positionMs, qint64(100000));
        QCOMPARE(store.progress(QStringLiteral("b")).positionMs, qint64(500000));
        QVERIFY(store.lists().size() == 1 && store.count() == 0);   // nur Fortschritt, keine Listen
    }

    // Sicherung: alle Listen und Fortschritt auch nicht markierter Sessions; alte Version 1 lesbar
    void backupWithLists()
    {
        QTemporaryDir dir;
        BookmarkStore source;
        QVERIFY(source.open(dir.filePath(QStringLiteral("a.sqlite"))));
        QVERIFY(source.setMarked(QStringLiteral("m"), true));
        const QString hw = source.createList(QStringLiteral("Hardware"));
        QVERIFY(source.setOnList(QStringLiteral("m"), hw, true));
        source.saveProgress(QStringLiteral("other"), 1200000, 1200000);
        const ExchangeFile b = source.exportBackup(QString());
        QCOMPARE(b.kind, QStringLiteral("backup"));
        QCOMPARE(b.lists.size(), 2);
        QCOMPARE(b.sessions.size(), 2);
        QVERIFY(b.session(QStringLiteral("other"))->progress.watchedAt > 0);

        ExchangeFile parsed;
        QString err;
        QVERIFY(Exchange::parse(Exchange::toJson(b), &parsed, &err));
        BookmarkStore target;
        QVERIFY(target.open(dir.filePath(QStringLiteral("b.sqlite"))));
        BookmarkStore::ImportOptions opt;
        opt.knownGuids << QStringLiteral("m");
        QVERIFY(target.importExchange(parsed, opt).ok);
        // Standardliste der Sicherung geht in die eigene Standardliste
        QCOMPARE(target.lists().size(), 2);
        QVERIFY(target.isOnList(QStringLiteral("m"), target.defaultListId()));
        QCOMPARE(target.listsOf(QStringLiteral("m")).size(), 2);
        QVERIFY(target.progress(QStringLiteral("other")).watchedAt > 0);

        // Version 1: Markierungen auf die eigene Standardliste
        const QByteArray v1 = "{\"format\": \"chaosfish-backup\", \"version\": 1, \"sessions\": ["
                              "{\"guid\": \"old\", \"marked_at\": \"2026-12-27T00:00:00Z\"}]}";
        QVERIFY(Exchange::parse(v1, &parsed, &err));
        opt.knownGuids << QStringLiteral("old");
        QVERIFY(target.importExchange(parsed, opt).ok);
        QVERIFY(target.isOnList(QStringLiteral("old"), target.defaultListId()));
        QCOMPARE(target.lists().size(), 2);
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
