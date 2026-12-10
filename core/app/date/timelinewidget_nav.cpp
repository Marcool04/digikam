/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures - dates statistics map and navigation
 *
 * SPDX-FileCopyrightText: 2007-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2011-2012 by Andi Clemens <andi dot clemens at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "timelinewidget_p.h"

namespace Digikam
{

void TimeLineWidget::slotDatesMap(const QMap<QDateTime, int>& datesStatMap)
{
    // Clear all counts in all stats maps before to update it. Do not clear selections.

    QMap<int, Private::StatPair>::iterator it_iP;

    for (it_iP = d->yearStatMap.begin() ; it_iP != d->yearStatMap.end() ; ++it_iP)
    {
        it_iP.value().first = 0;
    }

    QMap<Private::YearRefPair, Private::StatPair>::iterator it_YP;

    for (it_YP = d->monthStatMap.begin() ; it_YP != d->monthStatMap.end() ; ++it_YP)
    {
        it_YP.value().first = 0;
    }

    for (it_YP = d->weekStatMap.begin() ; it_YP != d->weekStatMap.end() ; ++it_YP)
    {
        it_YP.value().first = 0;
    }

    for (it_YP = d->dayStatMap.begin() ; it_YP != d->dayStatMap.end() ; ++it_YP)
    {
        it_YP.value().first = 0;
    }

    // Parse all new Date stamp and store histogram stats relevant in maps.

    int count;
    QMap<QDateTime, int>::const_iterator it;

    if (datesStatMap.isEmpty())
    {
        d->minDateTime = QDateTime();
        d->maxDateTime = QDateTime();
    }
    else
    {
        d->minDateTime = datesStatMap.begin().key();
        d->maxDateTime = datesStatMap.begin().key();
    }

    for (it = datesStatMap.begin(); it != datesStatMap.end() ; ++it)
    {
        if (it.key() > d->maxDateTime)
        {
            d->maxDateTime = it.key();
        }

        if (it.key() < d->minDateTime)
        {
            d->minDateTime = it.key();
        }

        int year        = it.key().date().year();
        int month       = it.key().date().month();
        int day         = it.key().date().dayOfYear();
        int yearForWeek = year;  // Used with week shared between 2 years decade (Dec/Jan).

        int week        = it.key().date().weekNumber(&yearForWeek);

        // Stats Years values.

        it_iP           = d->yearStatMap.find(year);

        if (it_iP == d->yearStatMap.end())
        {
            count = it.value();
            d->yearStatMap.insert(year, Private::StatPair(count, Unselected));
        }
        else
        {
            it_iP.value().first += it.value();
            count                = it_iP.value().first;
        }

        if (d->maxCountByYear < count)
        {
            d->maxCountByYear = count;
        }

        // Stats Months values.

        it_YP = d->monthStatMap.find(Private::YearRefPair(year, month));

        if (it_YP == d->monthStatMap.end())
        {
            count = it.value();
            d->monthStatMap.insert(Private::YearRefPair(year, month),
                                   Private::StatPair(count, Unselected));
        }
        else
        {
            it_YP.value().first += it.value();
            count                = it_YP.value().first;
        }

        if (d->maxCountByMonth < count)
        {
            d->maxCountByMonth = count;
        }

        // Stats Weeks values.

        it_YP = d->weekStatMap.find(Private::YearRefPair(yearForWeek, week));

        if (it_YP == d->weekStatMap.end())
        {
            count = it.value();
            d->weekStatMap.insert(Private::YearRefPair(yearForWeek, week),
                                  Private::StatPair(count, Unselected));
        }
        else
        {
            it_YP.value().first += it.value();
            count                = it_YP.value().first;
        }

        if (d->maxCountByWeek < count)
        {
            d->maxCountByWeek = count;
        }

        // Stats Days values.

        it_YP = d->dayStatMap.find(Private::YearRefPair(year, day));

        if (it_YP == d->dayStatMap.end())
        {
            count = it.value();
            d->dayStatMap.insert(Private::YearRefPair(year, day),
                                 Private::StatPair(count, Unselected));
        }
        else
        {
            it_YP.value().first += it.value();
            count                = it_YP.value().first;
        }

        if (d->maxCountByDay < count)
        {
            d->maxCountByDay = count;
        }
    }

    if (!datesStatMap.isEmpty())
    {
        d->maxDateTime.setTime(QTime(0, 0, 0, 0));
        d->minDateTime.setTime(QTime(0, 0, 0, 0));
    }
    else
    {
        d->maxDateTime = d->refDateTime;
        d->minDateTime = d->refDateTime;
    }

    update();

    Q_EMIT signalDateMapChanged();
}

int TimeLineWidget::totalIndex() const
{
    if (d->minDateTime.isNull() || d->maxDateTime.isNull())
    {
        return 0;
    }

    return qRound(d->minDateTime.daysTo(d->maxDateTime) / daysOfTimeUnit());
}

int TimeLineWidget::indexForDateTime(const QDateTime& date) const
{
    if (d->minDateTime.isNull() || d->maxDateTime.isNull() || date.isNull())
    {
        return 0;
    }

    return (qRound(d->minDateTime.daysTo(date) / daysOfTimeUnit()));
}

int TimeLineWidget::indexForRefDateTime() const
{
    return (indexForDateTime(d->refDateTime));
}

int TimeLineWidget::indexForCursorDateTime() const
{
    return (indexForDateTime(d->cursorDateTime));
}

void TimeLineWidget::setCurrentIndex(int index)
{
    if (d->minDateTime.isNull() || d->maxDateTime.isNull())
    {
        return;
    }

    QDateTime dt = d->minDateTime.addDays(qRound(index * daysOfTimeUnit()));

    setRefDateTime(dt);
}

QDateTime TimeLineWidget::prevDateTime(const QDateTime& dt) const
{
    QDateTime prev;

    switch (d->timeUnit)
    {
        case Day:
        {
            prev = dt.addDays(-1);
            break;
        }

        case Week:
        {
            prev = dt.addDays(-7);
            break;
        }

        case Month:
        {
            prev = dt.addMonths(-1);
            break;
        }

        case Year:
        {
            prev = dt.addYears(-1);
            break;
        }
    }

    return prev;
}

QDateTime TimeLineWidget::nextDateTime(const QDateTime& dt) const
{
    QDateTime next;

    switch (d->timeUnit)
    {
        case Day:
        {
            next = dt.addDays(1);
            break;
        }

        case Week:
        {
            next = dt.addDays(7);
            break;
        }

        case Month:
        {
            next = dt.addMonths(1);
            break;
        }

        case Year:
        {
            next = dt.addYears(1);
            break;
        }
    }

    return next;
}

double TimeLineWidget::daysOfTimeUnit() const
{
    double days = 1.0;

    switch (d->timeUnit)
    {
        case Day:
        {
            break;
        }

        case Week:
        {
            days *= 7.0;
            break;
        }

        case Month:
        {
            days *= 30.43;
            break;
        }

        case Year:
        {
            days *= 365.2;
            break;
        }
    }

    return days;
}

int TimeLineWidget::maxCount() const
{
    int max = 1;

    switch (d->timeUnit)
    {
        case Day:
        {
            max = d->maxCountByDay;
            break;
        }

        case Week:
        {
            max = d->maxCountByWeek;
            break;
        }

        case Month:
        {
            max = d->maxCountByMonth;
            break;
        }

        case Year:
        {
            max = d->maxCountByYear;
            break;
        }
    }

    return max;
}

int TimeLineWidget::statForDateTime(const QDateTime& dt, SelectionMode& selected) const
{
    int count        = 0;
    int year         = dt.date().year();
    int month        = dt.date().month();
    int day          = dt.date().dayOfYear();
    int yearForWeek  = year;  // Used with week shared between 2 years decade (Dec/Jan).

    int week         = dt.date().weekNumber(&yearForWeek);

    selected         = Unselected;

    QMap<Private::YearRefPair, Private::StatPair>::const_iterator it;

    switch (d->timeUnit)
    {
        case Day:
        {
            it = d->dayStatMap.constFind(Private::YearRefPair(year, day));

            if (it != d->dayStatMap.constEnd())
            {
                count     = it.value().first;
                selected  = it.value().second;
            }

            break;
        }

        case Week:
        {
            it = d->weekStatMap.constFind(Private::YearRefPair(yearForWeek, week));

            if (it != d->weekStatMap.constEnd())
            {
                count     = it.value().first;
                selected  = it.value().second;
            }

            break;
        }

        case Month:
        {
            it = d->monthStatMap.constFind(Private::YearRefPair(year, month));

            if (it != d->monthStatMap.constEnd())
            {
                count     = it.value().first;
                selected  = it.value().second;
            }

            break;
        }

        case Year:
        {
            QMap<int, Private::StatPair>::const_iterator it2 = d->yearStatMap.constFind(year);

            if (it2 != d->yearStatMap.constEnd())
            {
                count     = it2.value().first;
                selected  = it2.value().second;
            }

            break;
        }
    }

    return count;
}

QDateTime TimeLineWidget::firstDayOfWeek(int year, int weekNumber) const
{
    // Search the first day of first week of year.
    // We start to scan from 1st December of year-1 because
    // first week of year OR last week of year-1 can be shared
    // between year-1 and year.

    QDateTime d1 = startOfDay(QDate(year - 1, 12, 1));
    QDateTime dt = d1;
    int weekYear = dt.date().year();
    int weekNum  = 0;

    do
    {
        dt      = dt.addDays(1);
        weekNum = dt.date().weekNumber(&weekYear);
    }
    while ((weekNum != 1) && (weekYear != year));

    dt = dt.addDays((weekNumber - 1) * 7);

    /*
        qCDebug(DIGIKAM_GENERAL_LOG) << "Year= " << year << " Week= " << weekNumber
                                     << " 1st day= " << dt;
    */

    return dt;
}

void TimeLineWidget::slotBackward()
{
    QDateTime ref = d->refDateTime;

    switch (d->timeUnit)
    {
        case Day:
        {
            for (int i = 0 ; i < 7 ; ++i)
            {
                ref = prevDateTime(ref);
            }

            break;
        }

        case Week:
        {
            for (int i = 0 ; i < 4 ; ++i)
            {
                ref = prevDateTime(ref);
            }

            break;
        }

        case Month:
        {
            for (int i = 0 ; i < 12 ; ++i)
            {
                ref = prevDateTime(ref);
            }

            break;
        }

        case Year:
        {
            for (int i = 0 ; i < 5 ; ++i)
            {
                ref = prevDateTime(ref);
            }

            break;
        }
    }

    if (ref < d->minDateTime)
    {
        ref = d->minDateTime;
    }

    setRefDateTime(ref);
}

void TimeLineWidget::slotPrevious()
{
    if (d->refDateTime <= d->minDateTime)
    {
        return;
    }

    QDateTime ref = prevDateTime(d->refDateTime);
    setRefDateTime(ref);
}

void TimeLineWidget::slotNext()
{
    if (d->refDateTime >= d->maxDateTime)
    {
        return;
    }

    QDateTime ref = nextDateTime(d->refDateTime);
    setRefDateTime(ref);
}

void TimeLineWidget::slotForward()
{
    QDateTime ref = d->refDateTime;

    switch (d->timeUnit)
    {
        case Day:
        {
            for (int i = 0 ; i < 7 ; ++i)
            {
                ref = nextDateTime(ref);
            }

            break;
        }

        case Week:
        {
            for (int i = 0 ; i < 4 ; ++i)
            {
                ref = nextDateTime(ref);
            }

            break;
        }

        case Month:
        {
            for (int i = 0; i < 12; ++i)
            {
                ref = nextDateTime(ref);
            }

            break;
        }

        case Year:
        {
            for (int i = 0 ; i < 5 ; ++i)
            {
                ref = nextDateTime(ref);
            }

            break;
        }
    }

    if (ref > d->maxDateTime)
    {
        ref = d->maxDateTime;
    }

    setRefDateTime(ref);
}

} // namespace Digikam
