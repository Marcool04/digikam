/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-22
 * Description : unit test for the counted transaction begin/commit/rollback pairing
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

class DBTransactionTest : public QObject
{
    Q_OBJECT

public:

    explicit DBTransactionTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void testCommitPersists();
    void testRollbackDiscardsAndBalancesCounter();
    void testUnpairedRollbackThenBeginStillTransactions();
    void testUnpairedCommitThenBeginStillTransactions();
    void testNestedTransactions();

private:

    bool queryRowCount(int& count);

private:

    QTemporaryDir m_tempDir;
};
