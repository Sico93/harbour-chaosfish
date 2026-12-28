// SPDX-License-Identifier: GPL-3.0-or-later
#include "bookmarkstore.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class TestBookmarkStore : public QObject
{
    Q_OBJECT

private slots:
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
