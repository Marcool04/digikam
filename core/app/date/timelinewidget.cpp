/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures - life cycle and date-time handling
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

TimeLineWidget::TimeLineWidget(QWidget* const parent)
    : QWidget(parent),
      d      (new Private)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setMouseTracking(true);
    setMinimumWidth(256);
    setMinimumHeight(192);

    QDateTime ref        = QDateTime::currentDateTime();
    setCursorDateTime(ref);
    setRefDateTime(ref);

    d->slotNextTimer     = new QTimer(this);
    d->slotPreviousTimer = new QTimer(this);

    d->slotNextTimer->setInterval(10);
    d->slotPreviousTimer->setInterval(10);

    connect(d->slotNextTimer, &QTimer::timeout,
            this, &TimeLineWidget::slotNext);

    connect(d->slotPreviousTimer, &QTimer::timeout,
            this, &TimeLineWidget::slotPrevious);

    connect(ThemeManager::instance(), SIGNAL(signalThemeChanged()),
            this, SLOT(slotThemeChanged()));
}

TimeLineWidget::~TimeLineWidget()
{
    delete d;
}

void TimeLineWidget::setTimeUnit(TimeUnit _timeUnit)
{
    d->timeUnit = _timeUnit;
    setCursorDateTime(cursorDateTime());
    setRefDateTime(cursorDateTime());
}

TimeLineWidget::TimeUnit TimeLineWidget::timeUnit() const
{
    return d->timeUnit;
}

void TimeLineWidget::setScaleMode(ScaleMode _scaleMode)
{
    d->scaleMode = _scaleMode;
    update();
}

TimeLineWidget::ScaleMode TimeLineWidget::scaleMode() const
{
    return d->scaleMode;
}

void TimeLineWidget::setCursorDateTime(const QDateTime& dateTime)
{
    QDateTime dt = dateTime;
    QDate date   = dt.date();
    dt.setTime(QTime(0, 0, 0, 0));

    switch (d->timeUnit)
    {
        case Week:
        {
            // Go to the first day of week.

            int weekYear = date.year(); // Changed for week shared between 2 years (Dec/Jan).

            int weekNb   = date.weekNumber(&weekYear);

            dt           = firstDayOfWeek(weekYear, weekNb);
            break;
        }

        case Month:
        {
            // Go to the first day of month.

            dt.setDate(QDate(date.year(), date.month(), 1));
            break;
        }

        case Year:
        {
            // Go to the first day of year.

            dt.setDate(QDate(date.year(), 1, 1));
            break;
        }

        default:
        {
            break;
        }
    }

    if (d->cursorDateTime == dt)
    {
        return;
    }

    d->cursorDateTime = dt;

    Q_EMIT signalCursorPositionChanged();
}

QDateTime TimeLineWidget::cursorDateTime() const
{
    return d->cursorDateTime;
}

int TimeLineWidget::cursorInfo(QString& infoDate) const
{
    SelectionMode selected;
    QDateTime dt = cursorDateTime();
    QDate date   = dt.date();

    switch (d->timeUnit)
    {
        case Day:
        {
            infoDate = QLocale().toString(date, QLocale::LongFormat);
            break;
        }

        case Week:
        {
            int weekNb    = date.weekNumber();
            QDate endDate = date.addDays(7);
            infoDate      = i18nc("@info: week #weeknumber - month name - year string\nStart:\tEnd: ",
                                  "Week #%1 - %2 %3\n%4\t%5",
                                  weekNb,
                                  QLocale().standaloneMonthName(date.month(), QLocale::LongFormat),
                                  QLocale().toString(date, QLatin1String("yyyy")),
                                  i18nc("@info: week properties", "Start: ") + QLocale().toString(date, QLatin1String("dd")),
                                  i18nc("@info: week properties", "End: ")   + QLocale().toString(endDate, QLatin1String("dd")));
            break;
        }

        case Month:
        {
            infoDate = i18nc("@info: month-name year-string",
                             "%1 %2",
                             QLocale().standaloneMonthName(date.month(), QLocale::LongFormat),
                             QLocale().toString(date, QLatin1String("yyyy")));
            break;
        }

        case Year:
        {
            infoDate = QLocale().toString(date, QLatin1String("yyyy"));
            break;
        }
    }

    return statForDateTime(dt, selected);
}

void TimeLineWidget::setRefDateTime(const QDateTime& dateTime)
{
    QDateTime dt = dateTime;
    QDate date   = dt.date();
    dt.setTime(QTime(0, 0, 0, 0));

    switch (d->timeUnit)
    {
        case Week:
        {
            // Go to the first day of week.

            int dayWeekOffset = (-1) * (date.dayOfWeek() - 1);
            dt = dt.addDays(dayWeekOffset);
            break;
        }

        case Month:
        {
            // Go to the first day of month.

            dt.setDate(QDate(date.year(), date.month(), 1));
            break;
        }

        case Year:
        {
            // Go to the first day of year.

            dt.setDate(QDate(date.year(), 1, 1));
            break;
        }

        default:
        {
            break;
        }
    }

    d->refDateTime = dt;
    update();

    Q_EMIT signalRefDateTimeChanged();
}

void TimeLineWidget::slotThemeChanged()
{
    update();
}

} // namespace Digikam

#include "moc_timelinewidget.cpp"
