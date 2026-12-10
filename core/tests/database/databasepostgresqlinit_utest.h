/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test program for digiKam PostgreSQL database init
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

class DatabasePostgreSQLInitTest : public QObject
{
    Q_OBJECT

public:

    explicit DatabasePostgreSQLInitTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    /**
     * Open the four logical databases in one PostgreSQL database using four
     * distinct schemas, initialize the schema and check the reported version.
     */
    void testPostgreSQLInit();

    /**
     * Two logical databases in the SAME physical database with DIFFERENT
     * schemas must not see each other's rows (search_path isolation).
     */
    void testSchemaIsolation();

private:

    bool connectAndCheckReady();

    void shutDownAndClean();

    QString m_filesPath;              ///< Path to image to import in database.
    QString m_tempPath;               ///< The temporary path to store file to process unit test.
    QDir    m_tempDir;                ///< Same that previous as QDir object.
    QString m_error;                  ///< The reason why the test is skipped, empty if not.
};
