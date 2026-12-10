/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test program for digiKam PostgreSQL schema behavior
 *               (TagsTree triggers, REPLACE upserts, vacuum)
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>
#include <QDir>
#include <QString>

class DatabasePostgreSQLSchemaTest : public QObject
{
    Q_OBJECT

public:

    explicit DatabasePostgreSQLSchemaTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    /**
     * The insert/delete/move TagsTree triggers must keep the closure table
     * consistent: ancestors visible, descendants correct, no stale rows
     * after a tag move.
     */
    void testTagsTreeTriggers();

    /**
     * REPLACE INTO statements hardcoded in C++ (rewritten to upserts at
     * prepare time) must overwrite the previous value instead of failing
     * on the unique constraint.
     */
    void testReplaceIntoUpsert();

    /**
     * VACUUM must run outside a transaction block (PostgreSQL refuses
     * VACUUM inside BEGIN...COMMIT).
     */
    void testVacuum();

private:

    bool connectAndCheckReady();

    void shutDownAndClean();

    QString m_filesPath;              ///< Path to image to import in database.
    QString m_tempPath;               ///< The temporary path to store file to process unit test.
    QDir    m_tempDir;                ///< Same that previous as QDir object.
    QString m_error;                  ///< The reason why the test is skipped, empty if not.
};
