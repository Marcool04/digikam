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

#pragma once

// Qt includes

#include <QString>

// Local includes

#include "digikam_export.h"

namespace Digikam
{

/**
 * @brief Free functions to translate MySQL-flavored SQL statements shipped in
 * C++ sources into PostgreSQL dialect at prepare time.
 *
 * digiKam hardcodes a handful of `REPLACE INTO` statements (MySQL upsert)
 * directly in `core/libs/database` and `core/utilities` sources. PostgreSQL
 * has no REPLACE: these statements are translated to `INSERT ... ON CONFLICT
 * ... DO UPDATE` here, keyed by an explicit table -> conflict-target map
 * derived from the schema constraints in `dbconfig.xml.cmake.in`.
 *
 * The module performs a pure string transform and does not depend on Qt SQL.
 */
namespace DbEngineSqlRewrite
{

/**
 * @brief Rewrite MySQL `REPLACE INTO` statements to PostgreSQL upserts.
 *
 * Handles the statement shapes used in digiKam C++ sources:
 * - `REPLACE INTO T (cols) VALUES (values)`
 * - `REPLACE INTO T (cols) SELECT ...` (migration copies)
 * - bare `REPLACE INTO T VALUES (values)` (columns expanded from the map)
 *
 * Tables without any UNIQUE / PRIMARY KEY constraint are rewritten to a plain
 * INSERT, mirroring the MySQL semantics of REPLACE there.
 *
 * @param sql statement text, possibly containing `REPLACE INTO`
 *
 * @return the rewritten statement, or @p sql unchanged if it contains no
 *         REPLACE INTO, or a warning is emitted and the original returned
 *         if the table is not mapped (fail loud so unmapped tables are
 *         caught by unit tests and logs).
 */
DIGIKAM_EXPORT QString rewriteReplaceIntoForPostgreSQL(const QString& sql);

} // namespace DbEngineSqlRewrite

} // namespace Digikam
