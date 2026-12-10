/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-04-15
 * Description : Database engine abstract database backend
 *
 * SPDX-FileCopyrightText: 2007-2012 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbenginebackend_p.h"

// C++ includes

#include <iterator>

// Qt includes

#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlDriver>
#include <QSqlError>
#include <QSqlRecord>
#include <QThread>
#include <QTime>

// Local includes

#include "digikam_debug.h"
#include "digikam_globals.h"
#include "dbengineactiontype.h"
#include "dbenginesqlrewrite.h"

namespace Digikam
{

// -------------------------------------------------------------------------------------

QSqlQuery BdEngineBackend::execQuery(const QString& sql, const QVariant& boundValue1)
{
    QSqlQuery query = prepareQuery(sql);
/*
    qCDebug(DIGIKAM_DBENGINE_LOG) << "Trying to sql ["<< sql <<"] query ["<<query.lastQuery()<<"]";
*/
    execQuery(query, boundValue1);

    return query;
}

QSqlQuery BdEngineBackend::execQuery(const QString& sql,
                                     const QVariant& boundValue1,
                                     const QVariant& boundValue2)
{
    QSqlQuery query = prepareQuery(sql);
    execQuery(query, boundValue1, boundValue2);

    return query;
}

QSqlQuery BdEngineBackend::execQuery(const QString& sql,
                                     const QVariant& boundValue1,
                                     const QVariant& boundValue2,
                                     const QVariant& boundValue3)
{
    QSqlQuery query = prepareQuery(sql);
    execQuery(query, boundValue1, boundValue2, boundValue3);

    return query;
}

QSqlQuery BdEngineBackend::execQuery(const QString& sql,
                                     const QVariant& boundValue1,
                                     const QVariant& boundValue2,
                                     const QVariant& boundValue3,
                                     const QVariant& boundValue4)
{
    QSqlQuery query = prepareQuery(sql);
    execQuery(query, boundValue1, boundValue2, boundValue3, boundValue4);

    return query;
}

QSqlQuery BdEngineBackend::execQuery(const QString& sql,
                                     const QList<QVariant>& boundValues)
{
    QSqlQuery query = prepareQuery(sql);
    execQuery(query, boundValues);

    return query;
}

QSqlQuery BdEngineBackend::execQuery(const QString& sql)
{
    QSqlQuery query = prepareQuery(sql);
/*
    qCDebug(DIGIKAM_DBENGINE_LOG)<<"execQuery: Using statement ["<< query.lastQuery() <<"]";
*/
    exec(query);

    return query;
}

// -------------------------------------------------------------------------------------

void BdEngineBackend::execQuery(QSqlQuery& query, const QVariant& boundValue1)
{
    query.bindValue(0, boundValue1);
    exec(query);
}

void BdEngineBackend::execQuery(QSqlQuery& query,
                                const QVariant& boundValue1,
                                const QVariant& boundValue2)
{
    query.bindValue(0, boundValue1);
    query.bindValue(1, boundValue2);
    exec(query);
}

void BdEngineBackend::execQuery(QSqlQuery& query,
                                const QVariant& boundValue1,
                                const QVariant& boundValue2,
                                const QVariant& boundValue3)
{
    query.bindValue(0, boundValue1);
    query.bindValue(1, boundValue2);
    query.bindValue(2, boundValue3);
    exec(query);
}

void BdEngineBackend::execQuery(QSqlQuery& query,
                                const QVariant& boundValue1,
                                const QVariant& boundValue2,
                                const QVariant& boundValue3,
                                const QVariant& boundValue4)
{
    query.bindValue(0, boundValue1);
    query.bindValue(1, boundValue2);
    query.bindValue(2, boundValue3);
    query.bindValue(3, boundValue4);
    exec(query);
}

void BdEngineBackend::execQuery(QSqlQuery& query,
                                const QList<QVariant>& boundValues)
{
    for (int i = 0 ; i < boundValues.size() ; ++i)
    {
        query.bindValue(i, boundValues.at(i));
    }

    exec(query);
}

// -------------------------------------------------------------------------------------

QSqlQuery BdEngineBackend::execQuery(const QString& sql, const QMap<QString, QVariant>& bindingMap)
{
    QString preparedString = sql;
    QVariantList valuesToBind;

    if (!bindingMap.isEmpty())
    {
/*
        qCDebug(DIGIKAM_DBENGINE_LOG) << "Prepare statement [" << preparedString << "] with binding map [" << bindingMap << "]";
*/
        static QRegularExpression identifierRegExp(QLatin1String(":[A-Za-z0-9]+"));
        int pos = 0;

        while ((pos = preparedString.indexOf(identifierRegExp, pos)) != -1)
        {
            QRegularExpressionMatch regMatch = identifierRegExp.match(preparedString);
            QString namedPlaceholder         = regMatch.captured(0);

            QVariant placeHolderValue;

            if (bindingMap.contains(namedPlaceholder))
            {
                placeHolderValue = bindingMap.value(namedPlaceholder);
            }
            else
            {
                // The Qt PostgreSQL driver lowercases unquoted column names
                // in a query record ("fileSize" becomes "filesize"), so the
                // binding maps produced from such a record no longer match
                // the camelCase placeholders of the SQL statements (e.g. in
                // the database migration actions).  Fall back to a
                // case-insensitive lookup before reporting a setup error.

                QMap<QString, QVariant>::const_iterator it;

                for (it = bindingMap.constBegin() ; it != bindingMap.constEnd() ; ++it)
                {
                    if (it.key().compare(namedPlaceholder, Qt::CaseInsensitive) == 0)
                    {
                        placeHolderValue = it.value();
                        break;
                    }
                }
            }

            if (!placeHolderValue.isValid() && !bindingMap.contains(namedPlaceholder))
            {
                qCWarning(DIGIKAM_DBENGINE_LOG) << "Missing place holder" << namedPlaceholder
                                                << "in binding map. The following values are defined for this action:"
                                                << bindingMap.keys() <<". This is a setup error!";

                // TODO: What should we do here? How can we cancel that action?
            }

            QString replaceStr;

            if (placeHolderValue.userType() == qMetaTypeId<DbEngineActionType>())
            {
                DbEngineActionType actionType = placeHolderValue.value<DbEngineActionType>();
                bool isValue                  = actionType.isValue();
                QVariant value                = actionType.getActionValue();

                if      (value.typeId() == qMetaTypeId<QMap<QString, QVariant> >())
                {
                    QMap<QString, QVariant> placeHolderMap = value.toMap();
                    QMap<QString, QVariant>::const_iterator iterator;

                    for (iterator = placeHolderMap.constBegin() ; iterator != placeHolderMap.constEnd() ; ++iterator)
                    {
                        const QString& key     = iterator.key();
                        const QVariant& value2 = iterator.value();
                        replaceStr.append(key);
                        replaceStr.append(QLatin1String("= ?"));
                        valuesToBind.append(value2);

                        // Add a semicolon to the statement, if we are not on the last entry

                        if (std::next(iterator, 1) != placeHolderMap.constEnd())
                        {
                            replaceStr.append(QLatin1String(", "));
                        }
                    }
                }
                else if (value.typeId() == qMetaTypeId<QList<QVariant> >())
                {
                    QList<QVariant> placeHolderList = value.toList();
                    QList<QVariant>::const_iterator iterator;

                    for (iterator = placeHolderList.constBegin() ; iterator != placeHolderList.constEnd() ; ++iterator)
                    {
                        const QVariant& entry = *iterator;

                        if (isValue)
                        {
                            replaceStr.append(QLatin1String("?"));
                            valuesToBind.append(entry);
                        }
                        else
                        {
                            replaceStr.append(entry.value<QString>());
                        }

                        // Add a semicolon to the statement, if we are not on the last entry

                        if ((iterator + 1) != placeHolderList.constEnd())
                        {
                            replaceStr.append(QLatin1String(", "));
                        }
                    }
                }
                else if (value.typeId() == QMetaType::QStringList)
                {
                    QStringList placeHolderList = value.toStringList();
                    QStringList::const_iterator iterator;

                    for (iterator = placeHolderList.constBegin() ; iterator != placeHolderList.constEnd() ; ++iterator)
                    {
                        const QString& entry = *iterator;

                        if (isValue)
                        {
                            replaceStr.append(QLatin1String("?"));
                            valuesToBind.append(entry);
                        }
                        else
                        {
                            replaceStr.append(entry);
                        }

                        // Add a semicolon to the statement, if we are not on the last entry

                        if ((iterator+1) != placeHolderList.constEnd())
                        {
                            replaceStr.append(QLatin1String(", "));
                        }
                    }
                }
                else
                {
                    if (isValue)
                    {
                        replaceStr = QLatin1Char('?');
                        valuesToBind.append(value);
                    }
                    else
                    {
                        replaceStr = value.toString();
                    }
                }
            }
            else
            {
/*
                qCDebug(DIGIKAM_DBENGINE_LOG) << "Bind key ["<< namedPlaceholder << "] to value [" << bindingMap[namedPlaceholder] << "]";
*/
                valuesToBind.append(placeHolderValue);
                replaceStr = QLatin1Char('?');
            }

            preparedString = preparedString.replace(pos, regMatch.capturedLength(), replaceStr);
            pos            = 0; // reset pos
        }
    }
/*
    qCDebug(DIGIKAM_DBENGINE_LOG) << "Prepared statement [" << preparedString << "] values [" << valuesToBind << "]";
*/
    QSqlQuery query = prepareQuery(preparedString);

    for (int i = 0 ; i < valuesToBind.size() ; ++i)
    {
        query.bindValue(i, valuesToBind.at(i));
    }

    exec(query);

    return query;
}

bool BdEngineBackend::exec(QSqlQuery& query)
{
    Q_D(BdEngineBackend);

    if (!d->checkOperationStatus())
    {
        return false;
    }

    int retries = 0;

    Q_FOREVER
    {
/*
        qCDebug(DIGIKAM_DBENGINE_LOG) << "Trying to query ["
                                      << query.lastQuery()
                                      << "] values ["
                                      << query.boundValues()
                                      << "]";
*/

        if (query.exec())   // krazy:exclude=crashy
        {
            break;
        }
        else
        {
            if (queryErrorHandling(query, retries++))
            {
                // Workaround for an endless locked

                if (d->isSQLiteLockError(query))
                {
                    if (d->resetDatabaseForThread())
                    {
                        beginTransaction();
                    }

                    query = copyQuery(query);
                }

                continue;
            }
            else
            {
                return false;
            }
        }
    }

    return true;
}

bool BdEngineBackend::execBatch(QSqlQuery& query)
{
    Q_D(BdEngineBackend);

    if (!d->checkOperationStatus())
    {
        return false;
    }

    int retries = 0;

    Q_FOREVER
    {
        if (query.execBatch())
        {
            break;
        }
        else
        {
            if (queryErrorHandling(query, retries++))
            {
                // Workaround for an endless locked

                if (d->isSQLiteLockError(query))
                {
                    if (d->resetDatabaseForThread())
                    {
                        beginTransaction();
                    }

                    query = copyQuery(query);
                }

                continue;
            }
            else
            {
                return false;
            }
        }
    }

    return true;
}

QSqlQuery BdEngineBackend::prepareQuery(const QString& sql)
{
    // cppcheck-suppress constVariablePointer
    Q_D(BdEngineBackend);

    // Rewrite MySQL-flavored statements (REPLACE INTO) to PostgreSQL dialect.

    const QString finalSql = d->parameters.isPostgreSQL()
        ? DbEngineSqlRewrite::rewriteReplaceIntoForPostgreSQL(sql)
        : sql;

    int retries = 0;

    Q_FOREVER
    {
        QSqlQuery query = getQuery();

        if (query.prepare(finalSql))
        {
            return query;
        }
        else
        {
            if (queryErrorHandling(query, retries++))
            {
                qCDebug(DIGIKAM_DBENGINE_LOG) << "Retry preparing query";

                continue;
            }
            else
            {
                return query;
            }
        }
    }
}

QSqlQuery BdEngineBackend::copyQuery(const QSqlQuery& old)
{
/*
    qCDebug(DIGIKAM_DBENGINE_LOG) << "Last query was [" << old.lastQuery() << "]";
*/
    QSqlQuery query = prepareQuery(old.lastQuery());
    query.setForwardOnly(old.isForwardOnly());

    // only for positional binding

    QVariantList boundValues = old.boundValues();

    for (const QVariant& value : std::as_const(boundValues))
    {
/*
        qCDebug(DIGIKAM_DBENGINE_LOG) << "Bind value to query ["<<value<<"]";
*/
        query.addBindValue(value);
    }

    return query;
}

QSqlQuery BdEngineBackend::getQuery()
{
    Q_D(BdEngineBackend);
    QSqlDatabase db = d->databaseForThread();

    QSqlQuery query(db);
    query.setForwardOnly(true);

    return query;
}

} // namespace Digikam
