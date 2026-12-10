/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-25
 * Description : Unit tests for DbEngineSqlRewrite (PostgreSQL REPLACE INTO rewrite)
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// Qt includes

#include <QTest>

// Local includes

#include "dbenginesqlrewrite.h"

using namespace Digikam;

namespace
{

bool containsCI(const QString& haystack, const char* const needle)
{
    return haystack.contains(QLatin1String(needle), Qt::CaseInsensitive);
}

} // anonymous namespace

class DbEngineSqlRewriteTest : public QObject
{
    Q_OBJECT

public:

    explicit DbEngineSqlRewriteTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    /**
     * Brief test 1: bare VALUES form for the Settings table.
     */
    void replaceInto_settings_becomesOnConflict()
    {
        const QString in  = QLatin1String("REPLACE INTO Settings VALUES (?,?);");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QVERIFY(containsCI(out, "INSERT INTO Settings"));
        QVERIFY(containsCI(out, "ON CONFLICT"));
        QVERIFY(!containsCI(out, "REPLACE INTO"));
    }

    /**
     * Brief test 2: column list form with composite conflict target.
     */
    void replaceInto_imageTags_usesCompositeConflict()
    {
        const QString in  = QLatin1String(
            "REPLACE INTO ImageTags (imageid, tagid) VALUES (?, ?);");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QVERIFY(containsCI(out, "(imageid, tagid)"));
        QVERIFY(containsCI(out, "ON CONFLICT"));
    }

    /**
     * Bare VALUES form must expand the full column list from the schema map
     * (coredb.cpp setSetting: "REPLACE INTO Settings VALUES (?,?);").
     */
    void bareValues_settings_expandsFullColumnList()
    {
        const QString in  = QLatin1String("REPLACE INTO Settings VALUES (?,?);");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QVERIFY(containsCI(out,
                           "INSERT INTO Settings (keyword, value) VALUES (?,?) "
                           "ON CONFLICT (keyword) DO UPDATE SET "
                           "keyword=EXCLUDED.keyword, value=EXCLUDED.value;"));
        QVERIFY(!containsCI(out, "REPLACE INTO"));
    }

    /**
     * Value-form REPLACE statements as written in coredb.cpp, with the conflict
     * targets derived from the UNIQUE / PRIMARY KEY constraints of the schema.
     */
    void valueForm_coreTables_useMappedConflictTargets()
    {
        struct Row
        {
            const char* statement;
            const char* conflict;
        };

        const Row rows[] =
        {
            // coredb.cpp addAlbumRoot
            {
                "REPLACE INTO AlbumRoots (type, label, status, identifier, specificPath, caseSensitivity) "
                "VALUES(?, ?, 0, ?, ?, 0);",
                "ON CONFLICT (identifier, specificPath)"
            },
            // coredb.cpp addAlbum
            {
                "REPLACE INTO Albums (albumRoot, relativePath, date, caption, collection) "
                "VALUES(?, ?, ?, ?, ?);",
                "ON CONFLICT (albumRoot, relativePath)"
            },
            // coredb.cpp addToDownloadHistory
            {
                "REPLACE INTO DownloadHistory "
                "(identifier, filename, filesize, filedate) "
                " VALUES (?,?,?,?);",
                "ON CONFLICT (identifier, filename, filesize, filedate)"
            },
            // coredb.cpp addItemTag / addItemTags (also via prepareQuery)
            {
                "REPLACE INTO ImageTags (imageid, tagid) "
                "VALUES(?, ?);",
                "ON CONFLICT (imageid, tagid)"
            },
            // coredb.cpp addItem
            {
                "REPLACE INTO Images "
                "( album, name, status, category, modificationDate, fileSize, uniqueHash ) "
                " VALUES (?,?,?,?,?,?,?);",
                "ON CONFLICT (album, name)"
            }
        };

        for (const Row& row : rows)
        {
            const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(
                                    QLatin1String(row.statement));

            QVERIFY2(containsCI(out, "INSERT INTO"),
                     qPrintable(QString(QLatin1String("INSERT missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(containsCI(out, row.conflict),
                     qPrintable(QString(QLatin1String("conflict target missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(!containsCI(out, "REPLACE INTO"),
                     qPrintable(QString(QLatin1String("REPLACE survived for: ")) + QLatin1String(row.statement)));
        }
    }

    /**
     * Value-form REPLACE statements for metadata, thumbs, similarity and face
     * settings tables (coredb.cpp, thumbsdb.cpp, similaritydb.cpp, haariface.cpp).
     */
    void valueForm_metadataAndThumbTables_useMappedConflictTargets()
    {
        struct Row
        {
            const char* statement;
            const char* conflict;
        };

        const Row rows[] =
        {
            // coredb.cpp addImageInformation / setImageMetadata dynamic shapes
            {
                "REPLACE INTO ImageInformation ( imageid, rating, creationDate, digitizationDate, "
                "orientation, width, height, format, colorDepth, colorModel ) "
                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
                "ON CONFLICT (imageid)"
            },
            {
                "REPLACE INTO ImageMetadata ( imageid, make, model, lens, aperture ) "
                "VALUES (?, ?, ?, ?, ?);",
                "ON CONFLICT (imageid)"
            },
            {
                "REPLACE INTO VideoMetadata ( imageid, aspectRatio, duration ) "
                "VALUES (?, ?, ?);",
                "ON CONFLICT (imageid)"
            },
            {
                "REPLACE INTO ImagePositions ( imageid, latitude, longitude ) "
                "VALUES (?, ?, ?);",
                "ON CONFLICT (imageid)"
            },
            // coredb.cpp addImageComment
            {
                "REPLACE INTO ImageComments "
                "( imageid, type, language, author, date, comment ) "
                " VALUES (?,?,?,?,?,?);",
                "ON CONFLICT (imageid, type, language, author)"
            },
            // coredb.cpp setImageProperty
            {
                "REPLACE INTO ImageProperties "
                "(imageid, property, value) "
                " VALUES(?, ?, ?);",
                "ON CONFLICT (imageid, property)"
            },
            // coredb.cpp addItemCopyright
            {
                "REPLACE INTO ImageCopyright "
                "(imageid, property, value, extraValue) "
                " VALUES(?, ?, ?, ?);",
                "ON CONFLICT (imageid, property, value, extraValue)"
            },
            // coredb.cpp addImageRelation(s)
            {
                "REPLACE INTO ImageRelations (subject, object, type) "
                "VALUES (?, ?, ?);",
                "ON CONFLICT (subject, object, type)"
            },
            // haariface.cpp / similaritydb.cpp
            {
                "REPLACE INTO ImageHaarMatrix "
                " (imageid, modificationDate, uniqueHash, matrix) "
                " VALUES(?, ?, ?, ?);",
                "ON CONFLICT (imageid)"
            },
            // similaritydb.cpp
            {
                "REPLACE INTO ImageSimilarity "
                "(imageid1, imageid2, algorithm, value) "
                " VALUES(?, ?, ?, ?);",
                "ON CONFLICT (imageid1, imageid2, algorithm)"
            },
            // thumbsdb.cpp insertUniqueHash
            {
                "REPLACE INTO UniqueHashes (uniqueHash, fileSize, thumbId) VALUES (?,?,?);",
                "ON CONFLICT (uniqueHash, fileSize)"
            },
            // thumbsdb.cpp insertFilePath
            {
                "REPLACE INTO FilePaths (path, thumbId) VALUES (?,?);",
                "ON CONFLICT (path)"
            },
            // thumbsdb.cpp insertCustomIdentifier
            {
                "REPLACE INTO CustomIdentifiers (identifier, thumbId) VALUES (?,?);",
                "ON CONFLICT (identifier)"
            },
            // thumbsdb.cpp replaceThumbnail
            {
                "REPLACE INTO Thumbnails (id, type, modificationDate, orientationHint, data) VALUES(?, ?, ?, ?, ?);",
                "ON CONFLICT (id)"
            }
        };

        for (const Row& row : rows)
        {
            const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(
                                    QLatin1String(row.statement));

            QVERIFY2(containsCI(out, "INSERT INTO"),
                     qPrintable(QString(QLatin1String("INSERT missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(containsCI(out, row.conflict),
                     qPrintable(QString(QLatin1String("conflict target missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(!containsCI(out, "REPLACE INTO"),
                     qPrintable(QString(QLatin1String("REPLACE survived for: ")) + QLatin1String(row.statement)));
        }
    }

    /**
     * Migration INSERT ... SELECT REPLACE statements from coredbschemaupdater.cpp
     * and similaritydb.cpp: ON CONFLICT must trail the SELECT.
     */
    void selectForm_migrationStatements_upsertAfterSelect()
    {
        struct Row
        {
            const char* statement;
            const char* conflict;
        };

        const Row rows[] =
        {
            // coredbschemaupdater.cpp populate albums
            {
                "REPLACE INTO Albums "
                " (id, albumRoot, relativePath, date, caption, collection, icon) "
                "SELECT id, ?, url, date, caption, collection, icon "
                " FROM AlbumsV3;",
                "ON CONFLICT (albumRoot, relativePath)"
            },
            // coredbschemaupdater.cpp populate images
            {
                "REPLACE INTO Images "
                " (id, album, name, status, category, modificationDate, fileSize, uniqueHash) "
                "SELECT id, dirid, name, ?, ?, NULL, NULL, NULL"
                " FROM ImagesV3;",
                "ON CONFLICT (album, name)"
            },
            // coredbschemaupdater.cpp seed image information
            {
                "REPLACE INTO ImageInformation (imageId) SELECT id FROM Images;",
                "ON CONFLICT (imageid)"
            },
            // coredbschemaupdater.cpp migrate image comments (author not listed)
            {
                "REPLACE INTO ImageComments "
                " (imageid, type, language, comment) "
                "SELECT id, ?, ?, caption FROM ImagesV3;",
                "ON CONFLICT (imageid, type, language, author)"
            },
            // coredbschemaupdater.cpp port searches (twice in source)
            {
                "REPLACE INTO Searches "
                " (id, type, name, query) "
                "SELECT id, ?, name, url"
                " FROM SearchesV3;",
                "ON CONFLICT (id)"
            },
            // coredbschemaupdater.cpp import item positions
            {
                "REPLACE INTO ImagePositions "
                " (imageid, latitude, latitudeNumber, longitude, longitudeNumber, "
                " altitude, orientation, tilt, roll, accuracy, description) "
                "SELECT imageid, latitude, latitudeNumber, longitude, longitudeNumber, "
                " altitude, orientation, tilt, roll, 0, description "
                " FROM ItemPositionsTemp;",
                "ON CONFLICT (imageid)"
            },
            // similaritydb.cpp copySimilarityAttributes
            {
                "REPLACE INTO ImageHaarMatrix "
                "(imageid, modificationDate, uniqueHash, matrix) "
                "SELECT ?, modificationDate, uniqueHash, matrix "
                " FROM ImageHaarMatrix WHERE imageid=?;",
                "ON CONFLICT (imageid)"
            }
        };

        for (const Row& row : rows)
        {
            const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(
                                    QLatin1String(row.statement));

            QVERIFY2(containsCI(out, "INSERT INTO"),
                     qPrintable(QString(QLatin1String("INSERT missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(containsCI(out, "SELECT"),
                     qPrintable(QString(QLatin1String("SELECT body lost for: ")) + QLatin1String(row.statement)));
            QVERIFY2(containsCI(out, row.conflict),
                     qPrintable(QString(QLatin1String("conflict target missing for: ")) + QLatin1String(row.statement)));
            QVERIFY2(!containsCI(out, "REPLACE INTO"),
                     qPrintable(QString(QLatin1String("REPLACE survived for: ")) + QLatin1String(row.statement)));
        }
    }

    /**
     * copyImageAttributes (coredb.cpp): SELECT-form copies of one item's
     * attributes onto another image id.
     */
    void selectForm_copyImageAttributes_upserts()
    {
        const char* const statements[] =
        {
            "REPLACE INTO ImageInformation "
            "(imageid, rating, creationDate, digitizationDate, orientation, "
            " width, height, format, colorDepth, colorModel) "
            "SELECT ?, rating, creationDate, digitizationDate, orientation, "
            " width, height, format, colorDepth, colorModel "
            "FROM ImageInformation WHERE imageid=?;",

            "REPLACE INTO ImageMetadata "
            "(imageid, make, model, lens, aperture, focalLength, focalLength35, "
            " exposureTime, exposureProgram, exposureMode, sensitivity, flash, whiteBalance, "
            " whiteBalanceColorTemperature, meteringMode, subjectDistance, subjectDistanceCategory) "
            "SELECT ?, make, model, lens, aperture, focalLength, focalLength35, "
            " exposureTime, exposureProgram, exposureMode, sensitivity, flash, whiteBalance, "
            " whiteBalanceColorTemperature, meteringMode, subjectDistance, subjectDistanceCategory "
            "FROM ImageMetadata WHERE imageid=?;",

            "REPLACE INTO VideoMetadata "
            "(imageid, aspectRatio, audioBitRate, audioChannelType, audioCompressor, duration, "
            " frameRate, videoCodec) "
            "SELECT ?, aspectRatio, audioBitRate, audioChannelType, audioCompressor, duration, "
            " frameRate, videoCodec "
            "FROM VideoMetadata WHERE imageid=?;",

            "REPLACE INTO ImagePositions "
            "(imageid, latitude, latitudeNumber, longitude, longitudeNumber, "
            " altitude, orientation, tilt, roll, accuracy, description) "
            "SELECT ?, latitude, latitudeNumber, longitude, longitudeNumber, "
            " altitude, orientation, tilt, roll, accuracy, description "
            "FROM ImagePositions WHERE imageid=?;",

            "REPLACE INTO ImageComments "
            "(imageid, type, language, author, date, comment) "
            "SELECT ?, type, language, author, date, comment "
            "FROM ImageComments WHERE imageid=?;",

            "REPLACE INTO ImageCopyright "
            "(imageid, property, value, extraValue) "
            "SELECT ?, property, value, extraValue "
            "FROM ImageCopyright WHERE imageid=?;",

            "REPLACE INTO ImageHistory "
            "(imageid, uuid, history) "
            "SELECT ?, uuid, history "
            "FROM ImageHistory WHERE imageid=?;",

            "REPLACE INTO ImageRelations "
            "(subject, object, type) "
            "SELECT ?, object, type "
            "FROM ImageRelations WHERE subject=?;",

            "REPLACE INTO ImageRelations "
            "(subject, object, type) "
            "SELECT subject, ?, type "
            "FROM ImageRelations WHERE object=?;",

            "REPLACE INTO ImageProperties "
            "(imageid, property, value) "
            "SELECT ?, property, value "
            "FROM ImageProperties WHERE imageid=?;",

            "REPLACE INTO ImageTags "
            "(imageid, tagid) "
            "SELECT ?, tagid "
            "FROM ImageTags WHERE imageid=?;"
        };

        for (const char* const statement : statements)
        {
            const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(
                                    QLatin1String(statement));

            QVERIFY2(containsCI(out, "INSERT INTO"),
                     qPrintable(QString(QLatin1String("INSERT missing for: ")) + QLatin1String(statement)));
            QVERIFY2(containsCI(out, "ON CONFLICT"),
                     qPrintable(QString(QLatin1String("ON CONFLICT missing for: ")) + QLatin1String(statement)));
            QVERIFY2(containsCI(out, "DO UPDATE SET"),
                     qPrintable(QString(QLatin1String("DO UPDATE SET missing for: ")) + QLatin1String(statement)));
            QVERIFY2(!containsCI(out, "REPLACE INTO"),
                     qPrintable(QString(QLatin1String("REPLACE survived for: ")) + QLatin1String(statement)));
        }
    }

    /**
     * ImageTagProperties has no UNIQUE constraint and no primary key in any
     * schema: MariaDB REPLACE degrades to a plain INSERT there, so the rewrite
     * must not invent an ON CONFLICT clause.
     */
    void noUniqueConstraint_imageTagProperties_plainInsert()
    {
        const QString in  = QLatin1String(
            "REPLACE INTO ImageTagProperties "
            "(imageid, tagid, property, value) "
            "SELECT ?, tagid, property, value "
            "FROM ImageTagProperties WHERE imageid=?;");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QVERIFY(containsCI(out, "INSERT INTO ImageTagProperties"));
        QVERIFY(containsCI(out, "SELECT ?, tagid, property, value"));
        QVERIFY(!containsCI(out, "ON CONFLICT"));
        QVERIFY(!containsCI(out, "REPLACE INTO"));
    }

    /**
     * An unmapped table must fail loud: return the input unchanged after a
     * warning, so that unit tests and logs catch missing map entries.
     */
    void unknownTable_warnsAndReturnsUnchanged()
    {
        const QString in  = QLatin1String("REPLACE INTO UnknownTable (a, b) VALUES (?, ?);");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QCOMPARE(out, in);
    }

    /**
     * SQL without REPLACE INTO must pass through untouched.
     */
    void nonReplaceSql_passthrough()
    {
        const QString in  = QLatin1String("SELECT value FROM Settings WHERE keyword=?;");
        const QString out = DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(in);

        QCOMPARE(out, in);
    }
};

QTEST_GUILESS_MAIN(DbEngineSqlRewriteTest)

#include "dbenginesqlrewrite_utest.moc"
