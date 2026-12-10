/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures - selection management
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

void TimeLineWidget::slotResetSelection()
{
    resetSelection();
    update();
}

void TimeLineWidget::resetSelection()
{
    QMap<Private::YearRefPair, Private::StatPair>::iterator it;

    for (it = d->dayStatMap.begin() ; it != d->dayStatMap.end() ; ++it)
    {
        it.value().second = Unselected;
    }

    for (it = d->weekStatMap.begin() ; it != d->weekStatMap.end() ; ++it)
    {
        it.value().second = Unselected;
    }

    for (it = d->monthStatMap.begin() ; it != d->monthStatMap.end() ; ++it)
    {
        it.value().second = Unselected;
    }

    QMap<int, Private::StatPair>::iterator it2;

    for (it2 = d->yearStatMap.begin() ; it2 != d->yearStatMap.end() ; ++it2)
    {
        it2.value().second = Unselected;
    }
}

void TimeLineWidget::setSelectedDateRange(const DateRangeList& list)
{
    if (list.isEmpty())
    {
        return;
    }

    resetSelection();

    QDateTime start, end, dt;
    DateRangeList::const_iterator it;

    for (it = list.begin() ; it != list.end() ; ++it)
    {
        start = (*it).first;
        end   = (*it).second;

        if (end > start)
        {
            dt = start;

            do
            {
                setDateTimeSelected(dt, Selected);
                dt = dt.addDays(1);
            }
            while (dt < end);
        }
    }

    update();
}

DateRangeList TimeLineWidget::selectedDateRange(int& totalCount) const
{
    // We will parse all selections done on Days stats map.

    DateRangeList list;
    totalCount = 0;
    QMap<Private::YearRefPair, Private::StatPair>::iterator it3;
    QDateTime sdt, edt;
    QDate     date;

    if (d->selMinDateTime.isValid() &&
        d->selMaxDateTime.isValid() &&
        (d->selMinDateTime != d->selMaxDateTime))
    {
        for (it3 = d->dayStatMap.begin() ; it3 != d->dayStatMap.end() ; ++it3)
        {
            if (it3.value().second == Selected)
            {
                totalCount += it3.value().first;
            }
        }

        sdt = d->selMinDateTime;
        edt = nextDateTime(d->selMaxDateTime);
        list.append(DateRange(sdt, edt));
    }
    else
    {
        for (it3 = d->dayStatMap.begin() ; it3 != d->dayStatMap.end() ; ++it3)
        {
            if (it3.value().second == Selected)
            {
                date = QDate(it3.key().first, 1, 1);
                date = date.addDays(it3.key().second - 1);
                sdt  = startOfDay(date);
                edt  = sdt.addDays(1);
                list.append(DateRange(sdt, edt));
                totalCount += it3.value().first;
            }
        }
    }

    DateRangeList::const_iterator it, it2;

/*
        for (it = list.begin() ; it != list.end(); ++it)
        {
            qCDebug(DIGIKAM_GENERAL_LOG) << (*it).first.date().toString(Qt::ISODate) << " :: "
                                         << (*it).second.date().toString(Qt::ISODate);
        }

        qCDebug(DIGIKAM_GENERAL_LOG) << "Total Count of Items = " << totalCount;
*/

    // Group contiguous date ranges to optimize query on database.

    DateRangeList list2;
    QDateTime     first, second, first2, second2;

    for (it = list.constBegin() ; it != list.constEnd() ; ++it)
    {
        first  = (*it).first;
        second = (*it).second;
        it2    = it;

        do
        {
            ++it2;

            if (it2 != list.constEnd())
            {
                first2  = (*it2).first;
                second2 = (*it2).second;

                if (first2 == second)
                {
                    second = second2;
                    ++it;
                }
                else
                {
                    break;
                }
            }
        }
        while (it2 != list.constEnd());

        list2.append(DateRange(first, second));
    }

/*
        for (it = list2.begin() ; it != list2.end(); ++it)
        {
            qCDebug(DIGIKAM_GENERAL_LOG) << (*it).first.date().toString(Qt::ISODate) << " :: "
                                         << (*it).second.date().toString(Qt::ISODate);
        }
*/

    return list2;
}

void TimeLineWidget::setDateTimeSelected(const QDateTime& dt, SelectionMode selected)
{
    int year        = dt.date().year();
    int month       = dt.date().month();
    int yearForWeek = year;  // Used with week shared between 2 years decade (Dec/Jan).

    int week        = dt.date().weekNumber(&yearForWeek);

    QDateTime dts, dte;

    switch (d->timeUnit)
    {
        case Day:
        {
            dts = dt;
            dte = dts.addDays(1);
            setDaysRangeSelection(dts, dte, selected);
            break;
        }

        case Week:
        {
            dts = firstDayOfWeek(yearForWeek, week);
            dte = dts.addDays(7);
            setDaysRangeSelection(dts, dte, selected);
            updateWeekSelection(dts, dte);
            break;
        }

        case Month:
        {
            dts = startOfDay(QDate(year, month, 1));
            dte = dts.addDays(dts.date().daysInMonth());
            setDaysRangeSelection(dts, dte, selected);
            updateMonthSelection(dts, dte);
            break;
        }

        case Year:
        {
            dts = startOfDay(QDate(year, 1, 1));
            dte = dts.addDays(dts.date().daysInYear());
            setDaysRangeSelection(dts, dte, selected);
            updateYearSelection(dts, dte);
            break;
        }
    }
}

void TimeLineWidget::updateWeekSelection(const QDateTime& dts, const QDateTime& dte)
{
    QMap<Private::YearRefPair, Private::StatPair>::iterator it;
    QDateTime dtsWeek, dteWeek, dt;
    int week;
    int yearForWeek;  // Used with week shared between 2 years decade (Dec/Jan).
    dt = dts;

    do
    {
        yearForWeek = dt.date().year();
        week        = dt.date().weekNumber(&yearForWeek);
        dtsWeek     = firstDayOfWeek(yearForWeek, week);
        dteWeek     = dtsWeek.addDays(7);
        it          = d->weekStatMap.find(Private::YearRefPair(yearForWeek, week));

        if (it != d->weekStatMap.end())
        {
            it.value().second = checkSelectionForDaysRange(dtsWeek, dteWeek);
        }

        dt = dt.addDays(7);
    }
    while (dt <= dte);
}

void TimeLineWidget::updateMonthSelection(const QDateTime& dts, const QDateTime& dte)
{
    QMap<Private::YearRefPair, Private::StatPair>::iterator it;
    QDateTime dtsMonth, dteMonth, dt;
    int year, month;
    dt = dts;

    do
    {
        year     = dt.date().year();
        month    = dt.date().month();
        dtsMonth = startOfDay(QDate(year, month, 1));
        dteMonth = dtsMonth.addDays(dtsMonth.date().daysInMonth());
        it       = d->monthStatMap.find(Private::YearRefPair(year, month));

        if (it != d->monthStatMap.end())
        {
            it.value().second = checkSelectionForDaysRange(dtsMonth, dteMonth);
        }

        dt = dteMonth;
    }
    while (dt <= dte);
}

void TimeLineWidget::updateYearSelection(const QDateTime& dts, const QDateTime& dte)
{
    QMap<int, Private::StatPair>::iterator it;
    QDateTime dtsYear, dteYear, dt;
    int year;
    dt = dts;

    do
    {
        year    = dt.date().year();
        dtsYear = startOfDay(QDate(year, 1, 1));
        dteYear = dtsYear.addDays(dtsYear.date().daysInYear());
        it      = d->yearStatMap.find(year);

        if (it != d->yearStatMap.end())
        {
            it.value().second = checkSelectionForDaysRange(dtsYear, dteYear);
        }

        dt = dteYear;
    }
    while (dt <= dte);
}

void TimeLineWidget::updateAllSelection()
{
    QMap<Private::YearRefPair, Private::StatPair>::const_iterator it;
    QDateTime dts, dte;
    QDate     date;

    for (it = d->dayStatMap.constBegin() ; it != d->dayStatMap.constEnd() ; ++it)
    {
        if (it.value().second == Selected)
        {
            date = QDate(it.key().first, 1, 1);
            date = date.addDays(it.key().second - 1);
            dts  = startOfDay(date);
            dte  = dts.addDays(1);
            updateWeekSelection(dts, dte);
            updateMonthSelection(dts, dte);
            updateYearSelection(dts, dte);
        }
    }
}

void TimeLineWidget::setDaysRangeSelection(const QDateTime& dts, const QDateTime& dte, SelectionMode selected)
{
    int year, day;
    QDateTime dt = dts;
    QMap<Private::YearRefPair, Private::StatPair>::iterator it;

    do
    {
        year = dt.date().year();
        day  = dt.date().dayOfYear();
        it   = d->dayStatMap.find(Private::YearRefPair(year, day));

        if (it != d->dayStatMap.end())
        {
            it.value().second = selected;
        }

        dt = dt.addDays(1);
    }
    while (dt < dte);
}

TimeLineWidget::SelectionMode TimeLineWidget::checkSelectionForDaysRange(const QDateTime& dts, const QDateTime& dte) const
{
    int year, day;
    int items    = 0;
    int itemsFuz = 0;
    int itemsSel = 0;
    QDateTime dt = dts;
    QMap<Private::YearRefPair, Private::StatPair>::iterator it;

    do
    {
        year = dt.date().year();
        day  = dt.date().dayOfYear();
        it   = d->dayStatMap.find(Private::YearRefPair(year, day));

        if (it != d->dayStatMap.end())
        {
            ++items;

            if (it.value().second != Unselected)
            {
                if (it.value().second == FuzzySelection)
                {
                    ++itemsFuz;
                }
                else
                {
                    ++itemsSel;
                }
            }
        }

        dt = dt.addDays(1);
    }
    while (dt < dte);

    if (items == 0)
    {
        return Unselected;
    }

    if ((itemsFuz == 0) && (itemsSel == 0))
    {
        return Unselected;
    }

    if (itemsFuz > 0)
    {
        return FuzzySelection;
    }

    if (items > itemsSel)
    {
        return FuzzySelection;
    }

    return Selected;
}

void TimeLineWidget::handleSelectionRange(const QDateTime& selEndDateTime)
{
    // Clamp start and end date-time of current contiguous selection.

    if (!selEndDateTime.isNull() && !d->selStartDateTime.isNull())
    {
        if      (
                 (selEndDateTime > d->selStartDateTime) &&
                 (selEndDateTime > d->selMaxDateTime)
                )
        {
            d->selMaxDateTime = selEndDateTime;
        }
        else if (
                 (selEndDateTime < d->selStartDateTime) &&
                 (selEndDateTime < d->selMinDateTime)
                )
        {
            d->selMinDateTime = selEndDateTime;
        }

        QDateTime dt = d->selMinDateTime;

        do
        {
            setDateTimeSelected(dt, Unselected);
            dt = nextDateTime(dt);
        }
        while (dt <= d->selMaxDateTime);
    }

    // Now perform selections on Date Maps.

    if (d->selMouseEvent)
    {
        if (!d->selStartDateTime.isNull() && !selEndDateTime.isNull())
        {
            QDateTime dt = d->selStartDateTime;

            if (selEndDateTime > d->selStartDateTime)
            {
                do
                {
                    setDateTimeSelected(dt, Selected);
                    dt = nextDateTime(dt);
                }
                while (dt <= selEndDateTime);
            }
            else
            {
                do
                {
                    setDateTimeSelected(dt, Selected);
                    dt = prevDateTime(dt);
                }
                while (dt >= selEndDateTime);
            }
        }
    }
}

} // namespace Digikam
