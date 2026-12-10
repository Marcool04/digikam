/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test for the PostgreSQL database parameters.
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// Qt includes.

#include <QTest>

// Local includes

#include "dbengineparameters.h"

using namespace Digikam;

class DbEngineParametersPostgreSQLTest : public QObject
{
    Q_OBJECT

public:

    explicit DbEngineParametersPostgreSQLTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void typeStringIsQPSQL()
    {
        QCOMPARE(DbEngineParameters::PostgreSQLDatabaseType(), QString::fromLatin1("QPSQL"));
    }

    void isPostgreSQL_detectsType()
    {
        DbEngineParameters p;
        p.databaseType = DbEngineParameters::PostgreSQLDatabaseType();

        QVERIFY(p.isPostgreSQL());
        QVERIFY(!p.isSQLite());
        QVERIFY(!p.isMariaDB());
    }

    void thumbnailParameters_swapsSchema()
    {
        DbEngineParameters p;
        p.databaseType             = DbEngineParameters::PostgreSQLDatabaseType();
        p.databaseNameCore         = QLatin1String("digikam");
        p.databaseNameThumbnails   = QLatin1String("digikam");
        p.schemaNameCore           = QLatin1String("digikam_core");
        p.schemaNameThumbnails     = QLatin1String("digikam_thumbs");
        const DbEngineParameters t = p.thumbnailParameters();

        QCOMPARE(t.databaseNameCore, QString::fromLatin1("digikam"));
        QCOMPARE(t.schemaNameCore,   QString::fromLatin1("digikam_thumbs"));
    }

    void configRoundTrip_schemas()
    {
        DbEngineParameters w;
        w.databaseType         = DbEngineParameters::PostgreSQLDatabaseType();
        w.hostName             = QLatin1String("db.example");
        w.port                 = 5432;
        w.databaseNameCore     = QLatin1String("digikam");
        w.schemaNameCore       = QLatin1String("core");
        w.schemaNameThumbnails = QLatin1String("thumbs");
        w.schemaNameFace       = QLatin1String("face");
        w.schemaNameSimilarity = QLatin1String("sim");
        w.writeToConfig(QLatin1String("Database Settings PostgreSQLTest"));

        DbEngineParameters r;
        r.readFromConfig(QLatin1String("Database Settings PostgreSQLTest"));

        QCOMPARE(r.databaseType, w.databaseType);
        QCOMPARE(r.schemaNameCore, w.schemaNameCore);
        QCOMPARE(r.schemaNameThumbnails, w.schemaNameThumbnails);
        QCOMPARE(r.schemaNameFace, w.schemaNameFace);
        QCOMPARE(r.schemaNameSimilarity, w.schemaNameSimilarity);
        QCOMPARE(r.port, 5432);
    }
};

QTEST_GUILESS_MAIN(DbEngineParametersPostgreSQLTest)

#include "dbengineparameters_postgresql_utest.moc"
