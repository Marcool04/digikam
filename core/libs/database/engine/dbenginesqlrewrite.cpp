/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-25
 * Description : SQL text rewriter for the PostgreSQL database backend
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbenginesqlrewrite.h"

// Qt includes

#include <QRegularExpression>
#include <QStringList>

// Local includes

#include "digikam_debug.h"

namespace Digikam
{

namespace DbEngineSqlRewrite
{

namespace
{

/**
 * One entry per table that appears in a hardcoded C++ `REPLACE INTO`
 * statement (grep over `core/libs/database` and `core/utilities`), plus the
 * settings tables reachable through XML dbaction statements executed via
 * prepareQuery.
 *
 * `conflictColumns` is derived from the UNIQUE / PRIMARY KEY constraints of
 * the CREATE TABLE definitions in `core/data/database/dbconfig.xml.cmake.in`
 * (QMYSQL block), which the PostgreSQL schema reproduces. An empty list means
 * the table has no unique constraint at all: MySQL `REPLACE` degrades to a
 * plain INSERT there, and so does the rewrite.
 */
struct ReplaceTableInfo
{
    const char* const table;
    const char* const conflictColumns;    ///< comma-separated, nullptr = none
    const char* const allColumns;         ///< full column list for bare VALUES
};

const ReplaceTableInfo s_replaceTables[] =
{
    // --- core DB ---------------------------------------------------------

    // UNIQUE(identifier, specificPath); addAlbumRoot() inserts without id
    {
        "AlbumRoots",
        "identifier, specificPath",
        "id, label, status, type, identifier, specificPath, caseSensitivity"
    },
    // UNIQUE(albumRoot, relativePath); addAlbum() inserts without id,
    // migration copies with explicit id still conflict on this pair
    {
        "Albums",
        "albumRoot, relativePath",
        "id, albumRoot, relativePath, date, caption, collection, icon, modificationDate"
    },
    // UNIQUE(album, name); addItem() inserts without id, migration copies
    // with explicit id still conflict on this pair
    {
        "Images",
        "album, name",
        "id, album, name, status, category, modificationDate, fileSize, uniqueHash, manualOrder"
    },
    // PRIMARY KEY imageid
    {
        "ImageInformation",
        "imageid",
        "imageid, rating, creationDate, digitizationDate, orientation, width, height, format, colorDepth, colorModel, timeZone"
    },
    // PRIMARY KEY imageid
    {
        "ImageMetadata",
        "imageid",
        "imageid, make, model, lens, aperture, focalLength, focalLength35, exposureTime, exposureProgram, exposureMode, sensitivity, flash, whiteBalance, whiteBalanceColorTemperature, meteringMode, subjectDistance, subjectDistanceCategory"
    },
    // PRIMARY KEY imageid
    {
        "VideoMetadata",
        "imageid",
        "imageid, aspectRatio, audioBitRate, audioChannelType, audioCompressor, duration, frameRate, exposureProgram, videoCodec"
    },
    // PRIMARY KEY imageid
    {
        "ImagePositions",
        "imageid",
        "imageid, latitude, latitudeNumber, longitude, longitudeNumber, altitude, orientation, tilt, roll, accuracy, description"
    },
    // UNIQUE(imageid, type, language, author); addImageComment() inserts
    // without id, migration inserts with NULL author
    {
        "ImageComments",
        "imageid, type, language, author",
        "id, imageid, type, language, author, date, comment"
    },
    // UNIQUE(imageid, property, value, extraValue); addItemCopyright() inserts without id
    {
        "ImageCopyright",
        "imageid, property, value, extraValue",
        "id, imageid, property, value, extraValue"
    },
    // PRIMARY KEY id; migration REPLACEs seed/migrate rows with explicit id
    {
        "Tags",
        "id",
        "id, pid, name, icon, iconkde"
    },
    // UNIQUE(imageid, tagid)
    {
        "ImageTags",
        "imageid, tagid",
        "imageid, tagid"
    },
    // UNIQUE(imageid, property)
    {
        "ImageProperties",
        "imageid, property",
        "imageid, property, value"
    },
    // PRIMARY KEY id
    {
        "Searches",
        "id",
        "id, type, name, query"
    },
    // UNIQUE(identifier, filename, filesize, filedate); addToDownloadHistory()
    // inserts without id
    {
        "DownloadHistory",
        "identifier, filename, filesize, filedate",
        "id, identifier, filename, filesize, filedate"
    },
    // UNIQUE(keyword)
    {
        "Settings",
        "keyword",
        "keyword, value"
    },
    // PRIMARY KEY imageid
    {
        "ImageHistory",
        "imageid",
        "imageid, uuid, history"
    },
    // UNIQUE(subject, object, type)
    {
        "ImageRelations",
        "subject, object, type",
        "subject, object, type"
    },
    // no UNIQUE constraint, no primary key: REPLACE degrades to plain INSERT
    {
        "ImageTagProperties",
        nullptr,
        "imageid, tagid, property, value"
    },

    // --- thumbnails DB ----------------------------------------------------

    // PRIMARY KEY id
    {
        "Thumbnails",
        "id",
        "id, type, modificationDate, orientationHint, data"
    },
    // UNIQUE(uniqueHash, fileSize)
    {
        "UniqueHashes",
        "uniqueHash, fileSize",
        "uniqueHash, fileSize, thumbId"
    },
    // UNIQUE(path)
    {
        "FilePaths",
        "path",
        "path, thumbId"
    },
    // UNIQUE(identifier)
    {
        "CustomIdentifiers",
        "identifier",
        "identifier, thumbId"
    },
    // UNIQUE(keyword); XML dbaction REPLACE passes through prepareQuery
    {
        "ThumbSettings",
        "keyword",
        "keyword, value"
    },

    // --- face DB ----------------------------------------------------------

    // UNIQUE(keyword); XML dbaction REPLACE passes through prepareQuery
    {
        "FaceSettings",
        "keyword",
        "keyword, value"
    },

    // --- similarity DB ----------------------------------------------------

    // PRIMARY KEY imageid
    {
        "ImageHaarMatrix",
        "imageid",
        "imageid, modificationDate, uniqueHash, matrix"
    },
    // UNIQUE(imageid1, imageid2, algorithm)
    {
        "ImageSimilarity",
        "imageid1, imageid2, algorithm",
        "imageid1, imageid2, algorithm, value"
    },
    // UNIQUE(keyword); XML dbaction REPLACE passes through prepareQuery
    {
        "SimilaritySettings",
        "keyword",
        "keyword, value"
    }
};

const ReplaceTableInfo* findTableInfo(const QString& table)
{
    for (const ReplaceTableInfo& info : s_replaceTables)
    {
        if (table.compare(QLatin1String(info.table), Qt::CaseInsensitive) == 0)
        {
            return &info;
        }
    }

    return nullptr;
}

QStringList splitColumnList(const char* const columns)
{
    QStringList names;
    const auto snames = QString::fromLatin1(columns).split(QLatin1Char(','), Qt::SkipEmptyParts);

    for (const QString& name : snames)
    {
        names << name.trimmed();
    }

    return names;
}

struct ParsedReplace
{
    QString table;        ///< table name
    QString columnList;   ///< column list including parens, empty if absent
    QString tail;         ///< text from VALUES/SELECT keyword to the end
};

bool parseReplaceStatement(const QString& sql, ParsedReplace& parsed)
{
    // digiKam's fixed shapes: the table name directly follows REPLACE INTO,
    // optionally an identifier column list, then VALUES or SELECT. Statements
    // may contain whitespace from concatenated string literals. The column
    // list alternative only accepts identifiers so that the bare VALUES form
    // "(?,?)" is not mistaken for a column list.

    static const QRegularExpression rx(
        QLatin1String("\\bREPLACE\\s+INTO\\s+([A-Za-z_][A-Za-z0-9_]*)"
                      "\\s*("
                      "\\(\\s*[A-Za-z_][A-Za-z0-9_]*"
                      "(?:\\s*,\\s*[A-Za-z_][A-Za-z0-9_]*)*\\s*\\)"
                      ")?"
                      "\\s*(VALUES|SELECT)\\b"),
        QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch match = rx.match(sql);

    if (!match.hasMatch())
    {
        return false;
    }

    parsed.table      = match.captured(1);
    parsed.columnList = match.captured(2);
    parsed.tail       = sql.mid(match.capturedStart(3));

    return true;
}

} // anonymous namespace

QString rewriteReplaceIntoForPostgreSQL(const QString& sql)
{
    ParsedReplace parsed;

    if (!parseReplaceStatement(sql, parsed))
    {
        return sql;
    }

    const ReplaceTableInfo* const info = findTableInfo(parsed.table);

    if (info == nullptr)
    {
        qCWarning(DIGIKAM_DBENGINE_LOG) << "DbEngineSqlRewrite: no conflict target mapped for table"
                                        << parsed.table
                                        << "- statement passed through unchanged:" << sql;

        return sql;
    }

    QStringList columns;

    if (!parsed.columnList.isEmpty())
    {
        // strip the outer parens and normalize whitespace

        const auto scols = parsed.columnList.mid(1, parsed.columnList.size() - 2)
                                                 .split(QLatin1Char(','), Qt::SkipEmptyParts);

        for (const QString& column : scols)
        {
            columns << column.trimmed();
        }
    }
    else
    {
        // bare VALUES form: expand the full column list from the schema map

        columns = splitColumnList(info->allColumns);
    }

    // body without trailing semicolon and whitespace

    QString body = parsed.tail.trimmed();

    while (body.endsWith(QLatin1Char(';')))
    {
        body.chop(1);
        body = body.trimmed();
    }

    QString result = QLatin1String("INSERT INTO ") + parsed.table;

    result += QLatin1String(" (") + columns.join(QLatin1String(", ")) + QLatin1String(")");
    result += QLatin1Char(' ') + body;

    if (info->conflictColumns == nullptr)
    {
        // no unique constraint: like MySQL REPLACE without a key, plain INSERT

        return (result + QLatin1Char(';'));
    }

    // MySQL REPLACE deletes the conflicting row and inserts the new one:
    // ON CONFLICT DO UPDATE with the proposed (EXCLUDED) values reproduces
    // this for the VALUES and the INSERT ... SELECT form alike (e.g. copying
    // item attributes must overwrite rows already present at the target id).

    result += QLatin1String(" ON CONFLICT (")
            + splitColumnList(info->conflictColumns).join(QLatin1String(", "))
            + QLatin1String(") DO UPDATE SET ");

    QStringList assignments;

    for (const QString& column : std::as_const(columns))
    {
        assignments << (column + QLatin1String("=EXCLUDED.") + column);
    }

    result += assignments.join(QLatin1String(", "));

    return (result + QLatin1Char(';'));
}

} // namespace DbEngineSqlRewrite

} // namespace Digikam
