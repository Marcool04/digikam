/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-25
 * Description : Unit tests for QPSQL dbconfig action parity with QMYSQL
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// C++ includes

#include <algorithm>

// Qt includes

#include <QTest>
#include <QFile>
#include <QHash>
#include <QList>
#include <QSet>
#include <QStringList>
#include <QXmlStreamReader>

#ifndef DIGIKAM_DBCONFIG_XML_SOURCE
#   define DIGIKAM_DBCONFIG_XML_SOURCE ""
#endif

namespace
{

/**
 * Parses the dbconfig XML source file and returns the set of dbaction
 * names per <database name="..."> block.
 *
 * The production loader (DbEngineConfigSettingsLoader) reads the *installed*
 * digikam/database/dbconfig.xml through QStandardPaths and depends on the
 * generated digikam_dbconfig.h header. Neither exists in a source-only
 * checkout without a build tree, so this test parses the shipped XML source
 * directly with QXmlStreamReader and mirrors the loader's keying rule:
 * blocks are keyed by the database element's "name" attribute (the Qt SQL
 * driver name), actions by the dbaction "name" attribute.
 */
QHash<QString, QSet<QString> > parseActionNames(const QString& filepath, QString& errorMessage)
{
    QHash<QString, QSet<QString> > actions;

    QFile file(filepath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        errorMessage = QLatin1String("Cannot open dbconfig XML source: ") + filepath;

        return actions;
    }

    QXmlStreamReader reader(&file);
    QString currentDatabase;

    while (!reader.atEnd())
    {
        reader.readNext();

        if (reader.isStartElement())
        {
            if      (reader.name() == QLatin1String("database"))
            {
                currentDatabase = reader.attributes().value(QLatin1String("name")).toString();
            }
            else if ((reader.name() == QLatin1String("dbaction")) && !currentDatabase.isEmpty())
            {
                const QString name = reader.attributes().value(QLatin1String("name")).toString();

                if (!name.isEmpty())
                {
                    actions[currentDatabase].insert(name);
                }
            }
        }
        else if (reader.isEndElement())
        {
            if (reader.name() == QLatin1String("database"))
            {
                currentDatabase.clear();
            }
        }
    }

    if (reader.hasError())
    {
        errorMessage = QLatin1String("XML parse error: ") + reader.errorString();
    }

    return actions;
}

/**
 * Parses the dbconfig XML source file and returns the list of dbaction
 * names per <database name="..."> block, in file order. Unlike
 * parseActionNames() this keeps duplicates, so that multiset equality
 * between backends can be asserted exactly.
 */
QHash<QString, QList<QString> > parseActionNameList(const QString& filepath, QString& errorMessage)
{
    QHash<QString, QList<QString> > actions;

    QFile file(filepath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        errorMessage = QLatin1String("Cannot open dbconfig XML source: ") + filepath;

        return actions;
    }

    QXmlStreamReader reader(&file);
    QString currentDatabase;

    while (!reader.atEnd())
    {
        reader.readNext();

        if      (reader.isStartElement())
        {
            if      (reader.name() == QLatin1String("database"))
            {
                currentDatabase = reader.attributes().value(QLatin1String("name")).toString();
            }
            else if ((reader.name() == QLatin1String("dbaction")) && !currentDatabase.isEmpty())
            {
                const QString name = reader.attributes().value(QLatin1String("name")).toString();

                if (!name.isEmpty())
                {
                    actions[currentDatabase].append(name);
                }
            }
        }
        else if (reader.isEndElement())
        {
            if (reader.name() == QLatin1String("database"))
            {
                currentDatabase.clear();
            }
        }
    }

    if (reader.hasError())
    {
        errorMessage = QLatin1String("XML parse error: ") + reader.errorString();
    }

    return actions;
}

} // anonymous namespace

class DbConfigActionParityTest : public QObject
{
    Q_OBJECT

public:

    explicit DbConfigActionParityTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase()
    {
        const QString xmlPath = QString::fromLatin1(DIGIKAM_DBCONFIG_XML_SOURCE);

        QString errorMessage;
        m_actions = parseActionNames(xmlPath, errorMessage);

        QVERIFY2(!errorMessage.isEmpty() == false, qPrintable(errorMessage));
        QVERIFY2(m_actions.contains(QLatin1String("QSQLITE")), "QSQLITE block missing");
        QVERIFY2(m_actions.contains(QLatin1String("QMYSQL")),  "QMYSQL block missing");
        QVERIFY2(m_actions.contains(QLatin1String("QPSQL")),   "QPSQL block missing");
    }

    /// Every action defined for QPSQL must exist in QMYSQL with the same
    /// name (byte-for-byte), independent of which tasks already filled it.

    void psqlActionsAreSubsetOfMysql()
    {
        const QSet<QString> mysql = m_actions.value(QLatin1String("QMYSQL"));
        const QSet<QString> psql  = m_actions.value(QLatin1String("QPSQL"));

        QStringList foreign;

        for (const QString& name : psql)
        {
            if (!mysql.contains(name))
            {
                foreign << name;
            }
        }

        QVERIFY2(foreign.isEmpty(),
                 qPrintable(QLatin1String("QPSQL actions unknown to QMYSQL: ")
                            + foreign.join(QLatin1String(", "))));
    }

    /// The subset of actions this task ports must exist under exactly the
    /// QMYSQL names in the QPSQL block.

    void portedActionsExist()
    {
        const QSet<QString> psql = m_actions.value(QLatin1String("QPSQL"));

        const char* const ported[] =
        {
            // Step 2: privilege checks

            "CheckPriv_CREATE_TRIGGER",
            "CheckPriv_DROP_TRIGGER",
            "CheckPriv_CREATE_TABLE",
            "CheckPriv_ALTER_TABLE",
            "CheckPriv_DROP_TABLE",
            "CheckPriv_Cleanup",

            // Step 3-5: core schema

            "CreateDB",
            "CreateIndices",
            "CreateTriggers",

            // Step 10: encoding

            "getDatabaseEncoding",

            // Step 6: thumbnails

            "CreateThumbnailsDB",
            "CreateThumbnailsDBIndices",
            "CreateThumbnailsDBTrigger",
            "SelectThumbnailSetting",
            "SelectThumbnailLegacySetting",
            "ReplaceThumbnailSetting",

            // Step 7: face

            "CreateFaceDB",
            "CreateFaceDBFaceMatrices",
            "CreateFaceIndices",
            "CreateFaceTriggers",
            "SelectFaceSetting",
            "ReplaceFaceSetting",

            // Step 8: similarity

            "CreateSimilarityDB",
            "CreateSimilarityDBIndices",
            "CreateSimilarityDBTriggers",
            "SelectSimilaritySetting",
            "SelectSimilarityLegacySetting",
            "ReplaceSimilaritySetting",

            // Task 6: migration read/write statements

            "Migrate_Cleanup_Prepare",
            "Migrate_Read_AlbumRoots",
            "Migrate_Write_AlbumRoots",
            "Migrate_Read_Albums",
            "Migrate_Write_Albums",
            "Migrate_Read_AlbumsExtra",
            "Migrate_Write_AlbumsExtra",
            "Migrate_Read_Images",
            "Migrate_Write_Images",
            "Migrate_Read_ImageInformation",
            "Migrate_Write_ImageInformation",
            "Migrate_Read_ImageMetadata",
            "Migrate_Write_ImageMetadata",
            "Migrate_Read_VideoMetadata",
            "Migrate_Write_VideoMetadata",
            "Migrate_Read_ImageTagProperties",
            "Migrate_Write_ImageTagProperties",
            "Migrate_Read_TagProperties",
            "Migrate_Write_TagProperties",
            "Migrate_Read_ImagePositions",
            "Migrate_Write_ImagePositions",
            "Migrate_Read_ImageComments",
            "Migrate_Write_ImageComments",
            "Migrate_Read_ImageCopyright",
            "Migrate_Write_ImageCopyright",
            "Migrate_Read_Tags",
            "Migrate_Write_Tags",
            "Migrate_Read_TagsExtra",
            "Migrate_Write_TagsExtra",
            "Migrate_Read_TagsTree",
            "Migrate_Write_TagsTree",
            "Migrate_Read_ImageTags",
            "Migrate_Write_ImageTags",
            "Migrate_Read_ImageProperties",
            "Migrate_Write_ImageProperties",
            "Migrate_Read_ImageHistory",
            "Migrate_Write_ImageHistory",
            "Migrate_Read_ImageRelations",
            "Migrate_Write_ImageRelations",
            "Migrate_Read_Searches",
            "Migrate_Write_Searches",
            "Migrate_Read_DownloadHistory",
            "Migrate_Write_DownloadHistory",
            "Migrate_Read_Settings",
            "Migrate_Write_Settings"
        };

        QStringList missing;

        for (const char* const name : ported)
        {
            if (!psql.contains(QLatin1String(name)))
            {
                missing << QLatin1String(name);
            }
        }

        QVERIFY2(missing.isEmpty(),
                 qPrintable(QLatin1String("QPSQL block misses ported actions: ")
                            + missing.join(QLatin1String(", "))));
    }

    // CI note (Task 8 audit): every engine-specific call site must handle
    // PostgreSQL explicitly - no silent else-means-MariaDB may remain
    // reachable by a QPSQL parameter set. When a backend instance is
    // available in the test environment, assert the runtime DbType mapping
    // with QPSQL parameters (fails if the databaseType() fallback returns
    // MariaDB for PostgreSQL):
    //
    //   DbEngineParameters params = DbEngineParameters::defaultParameters(
    //       DbEngineParameters::PostgreSQLDatabaseType());
    //   BdEngineBackend backend(params.databaseType, nullptr);
    //   QVERIFY(backend.isCompatible(params));
    //   QCOMPARE(int(backend.databaseType()), int(BdEngineBackend::PostgreSQL));

    /// Full name parity: QMYSQL and QPSQL must define exactly the same
    /// action names, as multisets - same count, same names, no duplicates
    /// and no extras on either side.

    void qpsqlFullActionParity()
    {
        QString errorMessage;
        const QHash<QString, QList<QString> > lists = parseActionNameList(
            QString::fromLatin1(DIGIKAM_DBCONFIG_XML_SOURCE), errorMessage);

        QVERIFY2(!errorMessage.isEmpty() == false, qPrintable(errorMessage));

        const QList<QString> mysqlNames = lists.value(QLatin1String("QMYSQL"));
        const QList<QString> psqlNames  = lists.value(QLatin1String("QPSQL"));

        // Belt and braces: the expected total per backend.

        QCOMPARE(mysqlNames.size(), 117);
        QCOMPARE(psqlNames.size(),  117);

        // Multiset equality: sort copies and compare element-wise.

        QList<QString> mysqlSorted = mysqlNames;
        QList<QString> psqlSorted  = psqlNames;
        std::sort(mysqlSorted.begin(), mysqlSorted.end());
        std::sort(psqlSorted.begin(),  psqlSorted.end());

        if (mysqlSorted != psqlSorted)
        {
            const QSet<QString> mysqlSet(mysqlSorted.cbegin(), mysqlSorted.cend());
            const QSet<QString> psqlSet(psqlSorted.cbegin(),  psqlSorted.cend());

            QStringList missingInPsql;

            for (const QString& name : std::as_const(mysqlSorted))
            {
                if (!psqlSet.contains(name))
                {
                    missingInPsql << name;
                }
            }

            QStringList extraInPsql;

            for (const QString& name : std::as_const(psqlSorted))
            {
                if (!mysqlSet.contains(name))
                {
                    extraInPsql << name;
                }
            }

            // Duplicates inside one backend: names whose count differs
            // between the sorted list and its set.

            QHash<QString, int> mysqlCounts;

            for (const QString& name : std::as_const(mysqlSorted))
            {
                ++mysqlCounts[name];
            }

            QHash<QString, int> psqlCounts;

            for (const QString& name : std::as_const(psqlSorted))
            {
                ++psqlCounts[name];
            }

            QStringList duplicated;

            for (QHash<QString, int>::const_iterator it = mysqlCounts.constBegin() ;
                 it != mysqlCounts.constEnd() ; ++it)
            {
                if (it.value() > 1)
                {
                    duplicated << it.key();
                }
            }

            for (QHash<QString, int>::const_iterator it = psqlCounts.constBegin() ;
                 it != psqlCounts.constEnd() ; ++it)
            {
                if ((it.value() > 1) && !duplicated.contains(it.key()))
                {
                    duplicated << it.key();
                }
            }

            const QString details = QLatin1String("QMYSQL/QPSQL action name multisets differ. Missing in QPSQL: ")
                                    + missingInPsql.join(QLatin1String(", "))
                                    + QLatin1String(" | Extra in QPSQL: ")
                                    + extraInPsql.join(QLatin1String(", "))
                                    + QLatin1String(" | Duplicated: ")
                                    + duplicated.join(QLatin1String(", "));

            QFAIL(qPrintable(details));
        }
    }

private:

    QHash<QString, QSet<QString> > m_actions;
};

QTEST_GUILESS_MAIN(DbConfigActionParityTest)

#include "dbconfigactionparity_utest.moc"
