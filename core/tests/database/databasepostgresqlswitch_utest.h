/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test for database switch/migration involving PostgreSQL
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

// Local includes

#include "dbengineparameters.h"

using namespace Digikam;

class DatabasePostgreSQLSwitchTest : public QObject
{
    Q_OBJECT

public:

    explicit DatabasePostgreSQLSwitchTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    /**
     * Seed a known SQLite database (album root, album, image, tag, settings,
     * thumbnail blob), copy it to PostgreSQL with CoreDbCopyManager and
     * verify the migrated rows, data and preserved ids on the PostgreSQL side.
     */
    void testSqliteToPostgreSQLCopy();

    /**
     * Copy the PostgreSQL database of the previous test back to a fresh
     * SQLite database and check the migrated rows (smoke level).
     */
    void testPostgreSQLToSqliteSmoke();

    /**
     * Copy from an internal MariaDB server to PostgreSQL. Skips when the
     * MariaDB binaries or the QMYSQL driver are not available.
     */
    void testMariaDBToPostgreSQL();

private:

    bool checkPostgreSQLReady();

    bool setDatabaseAndCheck(const DbEngineParameters& params);

    void shutDownAndClean();

    DbEngineParameters makePostgreSQLParameters(const QString& schemaSuffix);

    DbEngineParameters makeSqliteParameters(const QDir& dbDir);

private:

    QString    m_filesPath;       ///< Path to images to import in database.
    QString    m_tempPath;        ///< The temporary path to store file to process unit test.
    QDir       m_tempDir;         ///< Same that previous as QDir object.
    QString    m_db1Path;         ///< Temporary path to source database files.
    QDir       m_db1Dir;          ///< Same that previous as QDir object.
    QString    m_db2Path;         ///< Temporary path to target database files.
    QDir       m_db2Dir;          ///< Same that previous as QDir object.
    QString    m_db3Path;         ///< Temporary path for the internal MariaDB server.
    QDir       m_db3Dir;          ///< Same that previous as QDir object.
    QString    m_error;           ///< The reason why the test is skipped, empty if not.

    int        m_rootId  = -1;    ///< Album root id seeded into the source database.
    int        m_albumId = -1;    ///< Album id seeded into the source database.
    qlonglong  m_imageId = -1;    ///< Image id seeded into the source database.
    int        m_tagId   = -1;    ///< Tag id seeded into the source database.
};
