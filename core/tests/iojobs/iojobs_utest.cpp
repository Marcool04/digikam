/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2015-08-02
 * Description : Test the functions for dealing with DatabaseFields
 *
 * SPDX-FileCopyrightText: 2015 by Mohamed_Anwer <m_dot_anwer at gmx dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "iojobs_utest.h"

// Qt includes

#include <QTest>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <QThreadPool>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "iojob.h"
#include "iojobsthread.h"

using namespace Digikam;

namespace
{

    class TestIOJobsThread : public IOJobsThread
    {
        Q_OBJECT

    public:

        using IOJobsThread::IOJobsThread;

        int jobsFinished = 0;

    protected:

        void slotJobFinished() override
        {
            ++jobsFinished;
            ActionThreadBase::slotJobFinished();
        }
    };

    inline const QString& testFileName()
    {
        static const QString name = QLatin1String("test.png");
        return name;
    }

    inline const QString& testFolderName()
    {
        static const QString name = QLatin1String("test");
        return name;
    }

} // namespace

QString IOJobsTest::testFilePath() const
{
    return m_workDir.filePath(QLatin1String("src/") + testFileName());
}

QString IOJobsTest::testFolderPath() const
{
    return m_workDir.filePath(QLatin1String("src/") + testFolderName() + QLatin1Char('/'));
}

QString IOJobsTest::destPath() const
{
    return m_workDir.filePath(QLatin1String("dst/"));
}

void IOJobsTest::initTestCase()
{
    KLocalizedString::setApplicationDomain("digikam");
}

void IOJobsTest::init()
{
    QVERIFY2(m_workDir.isValid(), qPrintable(m_workDir.errorString()));
    QVERIFY(QDir().mkpath(testFolderPath()));
    QVERIFY(QDir().mkpath(destPath()));

    const QStringList sources = { testFilePath(), testFolderPath() + testFileName() };

    for (const QString& path : sources)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("test"), 4);
    }
}

void IOJobsTest::cleanup()
{
    if (m_workDir.isValid())
    {
        QVERIFY(QDir(m_workDir.filePath(QLatin1String("src"))).removeRecursively());
        QVERIFY(QDir(destPath()).removeRecursively());
    }
}

void IOJobsTest::copyAndMove()
{
    QFETCH(QString, src);
    QFETCH(QString, dst);
    QFETCH(bool,    isMove);
    QFETCH(bool,    shouldExistInDst);
    QFETCH(QString, pathToCheckInDst);

    QFileInfo srcFi(src);
    QFileInfo dstFi(dst);

    QUrl srcUrl              = QUrl::fromLocalFile(srcFi.absoluteFilePath());
    QUrl dstUrl              = QUrl::fromLocalFile(dstFi.absoluteFilePath());
    int operation            = (isMove ? IOJobData::MoveFiles : IOJobData::CopyFiles);

    IOJobData* const data    = new IOJobData(operation, QList<QUrl>() << srcUrl, dstUrl);
    CopyOrMoveJob* const job = new CopyOrMoveJob(data);

    QThreadPool::globalInstance()->start(job);
    QThreadPool::globalInstance()->waitForDone();

    delete job;
    delete data;

    QFileInfo dstFiAfterCopy(pathToCheckInDst);

    QCOMPARE(dstFiAfterCopy.exists(), shouldExistInDst);
    srcFi.refresh();
    QCOMPARE(srcFi.exists(), !isMove);
}

void IOJobsTest::copyAndMove_data()
{
    QTest::addColumn<QString>("src");
    QTest::addColumn<QString>("dst");
    QTest::addColumn<bool>("isMove");
    QTest::addColumn<bool>("shouldExistInDst");
    QTest::addColumn<QString>("pathToCheckInDst");

    QTest::newRow(qPrintable(QLatin1String("Copying file")))
            << testFilePath()
            << destPath()
            << false
            << true
            << (destPath() + testFileName());

    QTest::newRow(qPrintable(QLatin1String("Moving file")))
            << testFilePath()
            << destPath()
            << true
            << true
            << (destPath() + testFileName());

    QTest::newRow(qPrintable(QLatin1String("Copying Folder")))
            << testFolderPath()
            << destPath()
            << false
            << true
            << (destPath() + testFolderName() + QLatin1Char('/') + testFileName());

    QTest::newRow(qPrintable(QLatin1String("Moving Folder")))
            << testFolderPath()
            << destPath()
            << true
            << true
            << (destPath() + testFolderName() + QLatin1Char('/') + testFileName());
}

void IOJobsTest::fileConflicts()
{
    const QUrl first  = QUrl::fromLocalFile(testFilePath());
    const QUrl second = QUrl::fromLocalFile(QDir(testFolderPath()).filePath(testFileName()));
    const QUrl dest   = QUrl::fromLocalFile(destPath());

    IOJobData single(IOJobData::MoveFiles, QList<QUrl>() << first, dest);
    QCOMPARE(single.fileConflictCount(QStringList(), Qt::CaseSensitive), 0);
    QCOMPARE(single.fileConflictCount(QStringList() << testFileName(), Qt::CaseSensitive), 1);
    QCOMPARE(single.fileConflictCount(QStringList() << testFileName().toUpper(), Qt::CaseSensitive), 0);
    QCOMPARE(single.fileConflictCount(QStringList() << testFileName().toUpper(), Qt::CaseInsensitive), 1);

    IOJobData batch(IOJobData::MoveFiles, QList<QUrl>() << first << second, dest);
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseSensitive), 1);
    QCOMPARE(batch.fileConflictCount(QStringList() << testFileName(), Qt::CaseSensitive), 2);

    batch.setSourceUrls({ first, second, first });
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseSensitive), 2);
    QCOMPARE(batch.fileConflictCount(QStringList() << testFileName(), Qt::CaseSensitive), 3);

    const QUrl other = QUrl::fromLocalFile(testFolderPath() + QStringLiteral("other.png"));
    batch.setSourceUrls({ first, second, other, other });
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseSensitive), 2);
    QCOMPARE(batch.fileConflictCount({ testFileName(), QStringLiteral("other.png") }, Qt::CaseSensitive), 4);

    const QUrl upper = QUrl::fromLocalFile(testFolderPath() + testFileName().toUpper());
    batch.setSourceUrls({ first, upper });
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseSensitive), 0);
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseInsensitive), 1);
    QCOMPARE(batch.fileConflictCount({ testFileName(), testFileName().toUpper() }, Qt::CaseInsensitive), 2);

    const QUrl folder = QUrl::fromLocalFile(testFolderPath());
    batch.setSourceUrls({ folder.adjusted(QUrl::StripTrailingSlash), folder });
    QCOMPARE(batch.fileConflictCount(QStringList(), Qt::CaseSensitive), 1);
    QCOMPARE(batch.fileConflictCount(QStringList() << testFolderName(), Qt::CaseSensitive), 2);

    batch.setSourceUrls({});
    QCOMPARE(batch.fileConflictCount(QStringList() << testFileName(), Qt::CaseInsensitive), 0);
}

void IOJobsTest::batchCopyOrMove()
{
    QFETCH(bool,    destExists);
    QFETCH(bool,    autoRename);
    QFETCH(QString, secondName);
    QFETCH(QString, secondDestName);
    QFETCH(bool,    isMove);
    QFETCH(int,     expectedJobs);

    const QDir dest(destPath());
    const QString firstSrc  = testFilePath();
    const QString secondSrc = QDir(testFolderPath()).filePath(secondName);
    const QString firstDest = dest.filePath(testFileName());
    const QString renamed   = dest.filePath(QStringLiteral("test_v1.png"));
    const bool skipSecond   = secondDestName.isEmpty();

    const QList<QByteArray> contents = { "first source", "second source", "existing destination" };
    const QStringList paths          = { firstSrc, secondSrc, firstDest };

    for (int i = 0 ; i < (destExists ? 3 : 2) ; ++i)
    {
        QFile file(paths.at(i));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents.at(i)), contents.at(i).size());
    }

    const QList<QUrl> sources = { QUrl::fromLocalFile(firstSrc), QUrl::fromLocalFile(secondSrc) };
    const int operation       = (isMove ? IOJobData::MoveFiles : IOJobData::CopyFiles);
    IOJobData* const data     = new IOJobData(operation, sources, QUrl::fromLocalFile(destPath()));

    if (autoRename)
    {
        data->setFileConflict(IOJobData::AutoRename);
    }

    TestIOJobsThread thread(nullptr);
    thread.setMaximumNumberOfThreads(2);
    thread.copyOrMove(data);
    QCOMPARE(thread.maximumNumberOfThreads(), 2);

    thread.start();
    QTRY_VERIFY(!thread.isRunning());
    QCOMPARE(thread.jobsFinished, expectedJobs);
    QVERIFY2(thread.hasErrors() == skipSecond, qPrintable(thread.errorsList().join(QLatin1Char('\n'))));
    QCOMPARE(QFile::exists(firstSrc), !isMove);
    QCOMPARE(QFile::exists(secondSrc), !isMove || skipSecond);

    QFile first(destExists ? renamed : firstDest);
    QFile second(skipSecond ? secondSrc : dest.filePath(secondDestName));
    QVERIFY(first.open(QIODevice::ReadOnly));
    QVERIFY(second.open(QIODevice::ReadOnly));
    QCOMPARE(first.readAll(), contents.at(0));
    QCOMPARE(second.readAll(), contents.at(1));

    if (destExists)
    {
        QFile existing(firstDest);
        QVERIFY(existing.open(QIODevice::ReadOnly));
        QCOMPARE(existing.readAll(), contents.at(2));
    }
}

void IOJobsTest::batchCopyOrMove_data()
{
    QTest::addColumn<bool>("destExists");
    QTest::addColumn<bool>("autoRename");
    QTest::addColumn<QString>("secondName");
    QTest::addColumn<QString>("secondDestName");
    QTest::addColumn<bool>("isMove");
    QTest::addColumn<int>("expectedJobs");

    for (bool isMove : { false, true })
    {
        const QByteArray prefix = isMove ? "move: " : "copy: ";

        QTest::addRow("%sfree destination name", prefix.constData())
                << false << true << testFileName() << QStringLiteral("test_v1.png") << isMove << 1;

        QTest::addRow("%sexisting destination file", prefix.constData())
                << true << true << testFileName() << QStringLiteral("test_v2.png") << isMove << 1;

        QTest::addRow("%sskip incoming collision", prefix.constData())
                << false << false << testFileName() << QString() << isMove << 1;

        QTest::addRow("%srename collides with distinct incoming name", prefix.constData())
                << true << true << QStringLiteral("test_v1.png") << QStringLiteral("test_v2.png") << isMove << 1;

        QTest::addRow("%sdistinct incoming names", prefix.constData())
                << false << false << QStringLiteral("other.png") << QStringLiteral("other.png") << isMove << 2;
    }
}

void IOJobsTest::permanentDel()
{
    QFETCH(QString, srcToDel);

    QFileInfo fi(srcToDel);

    QUrl fileUrl          = QUrl::fromLocalFile(fi.absoluteFilePath());

    IOJobData* const data = new IOJobData(IOJobData::Delete, QList<QUrl>() << fileUrl);
    DeleteJob* job        = new DeleteJob(data);

    QThreadPool::globalInstance()->start(job);
    QThreadPool::globalInstance()->waitForDone();

    delete job;
    delete data;

    fi.refresh();
    QVERIFY(!fi.exists());
}

void IOJobsTest::permanentDel_data()
{
    QTest::addColumn<QString>("srcToDel");

    QTest::newRow(qPrintable(QLatin1String("Deleting File")))
            << testFilePath();

    QTest::newRow(qPrintable(QLatin1String("Deleting Folder")))
            << testFolderPath();
}

QTEST_GUILESS_MAIN(IOJobsTest)

#include "iojobs_utest.moc"
#include "moc_iojobs_utest.cpp"
