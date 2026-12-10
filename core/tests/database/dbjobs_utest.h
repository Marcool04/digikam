/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-03
 * Description : unit test for DB job threads around database teardown
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>
#include <QTemporaryDir>

class DBJobsTest : public QObject
{
    Q_OBJECT

public:

    explicit DBJobsTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void testTeardownEndsIdleJobThread();
    void testGuardRefusesJobThreadsAfterTeardown();
    void testRearmAcceptsJobThreads();

private:

    void initDatabase();
    void shutDownDatabase();

private:

    QTemporaryDir m_tempDir;
};
