/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-06
 * Description : a unit test to check that ExifTool ends when digiKam dies without shutting it down
 *
 * SPDX-FileCopyrightText: 2026 by Justus Schwartz <justus at gmx dot li>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "exiftoolorphan_utest.h"

// C includes

#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>

// Qt includes

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QProcess>
#include <QTest>
#include <QTextStream>
#include <QThread>

// Local includes

#include "exiftoolparser.h"
#include "exiftoolprocess.h"

using namespace Digikam;

namespace
{

const char childOption[]  = "--exiftool-child";
const int  noExifToolExit = 77;

/**
 * Starts ExifTool like digiKam does, prints its process id and waits to be killed.
 */
int runChild(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    const ExifToolParser* const parser = new ExifToolParser(qApp);

    if (!parser->exifToolAvailable())
    {
        return noExifToolExit;
    }

    QTextStream(stdout) << ExifToolProcess::instance()->processId() << Qt::endl;

    return app.exec();
}

} // namespace

void ExifToolOrphanTest::testExifToolEndsWhenParentIsKilled()
{
    // ExifTool becomes our child when its parent dies, so we can wait for it

    QVERIFY(prctl(PR_SET_CHILD_SUBREAPER, 1) == 0);

    QProcess child;
    child.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    child.start(QCoreApplication::applicationFilePath(), QStringList() << QLatin1String(childOption));

    QVERIFY(child.waitForStarted());

    if (!child.waitForReadyRead(30000))
    {
        child.waitForFinished();

        if ((child.exitStatus() == QProcess::NormalExit) && (child.exitCode() == noExifToolExit))
        {
            QSKIP("ExifTool is not available");
        }

        QFAIL("ExifTool could not be started");
    }

    const pid_t exifToolPid = child.readLine().trimmed().toInt();

    QVERIFY(exifToolPid > 0);

    // SIGKILL, so the child cannot shut down ExifTool

    child.kill();
    QVERIFY(child.waitForFinished());

    QDeadlineTimer deadline(10000);
    bool ended = false;

    while (!ended && !deadline.hasExpired())
    {
        QThread::msleep(100);
        ended = (waitpid(exifToolPid, nullptr, WNOHANG) == exifToolPid);
    }

    if (!ended)
    {
        ::kill(exifToolPid, SIGKILL);
        waitpid(exifToolPid, nullptr, 0);
    }

    QVERIFY2(ended, "ExifTool still runs after its parent was killed");
}

int main(int argc, char** argv)
{
    if ((argc > 1) && (qstrcmp(argv[1], childOption) == 0))
    {
        return runChild(argc, argv);
    }

    QCoreApplication app(argc, argv);
    ExifToolOrphanTest test;

    return QTest::qExec(&test, argc, argv);
}

#include "moc_exiftoolorphan_utest.cpp"
