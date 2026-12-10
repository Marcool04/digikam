/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures - widget rendering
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

int TimeLineWidget::calculateTop(int& val) const
{
    const int minimum_valid_height = 1;
    double max                     = (double)maxCount();
    int dim                        = height() - d->bottomMargin - d->topMargin;

    if (d->scaleMode == TimeLineWidget::LogScale)
    {
        if (max > 0.0)
        {
            max = log(max);
        }
        else
        {
            max = 1.0;
        }

        double logVal = 0;

        if (val <= 0)
        {
            logVal = 0;
        }
        else
        {
            logVal = log(val);
        }

        int pix = lround((logVal * dim) / max);

        if (val)
        {
            pix = qMax(pix, minimum_valid_height);
        }

        int top = dim + d->topMargin - pix;

        if (top < 0)
        {
            val = 0;
        }

        return top;
    }
    else
    {
        int pix = lround((val * dim) / max);

        if (val)
        {
            pix = qMax(pix, minimum_valid_height);
        }

        int top = dim + d->topMargin - pix;

        return top;
    }
}

void TimeLineWidget::paintItem(QPainter& p, const QRect& barRect,
                               const QDateTime& ref, const int& separatorPosition,
                               const QColor& dateColor, const QColor& subDateColor)
{
    switch (d->timeUnit)
    {
        case Day:
        {
            {
                p.save();
                QFont fnt = p.font();
                fnt.setPointSize(fnt.pointSize() - 4);
                p.setFont(fnt);
                p.setPen(subDateColor);
                QString txt = QLocale().standaloneDayName(ref.date().dayOfWeek(), QLocale::ShortFormat);
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() + ((barRect.width() - br.width()) / 2),
                           barRect.bottom() + br.height(), txt);
                p.restore();
            }

            if (ref.date().dayOfWeek() == 1)
            {
                p.setPen(dateColor);
                p.drawLine(barRect.left(), barRect.bottom(),
                           barRect.left(), barRect.bottom() + d->bottomMargin / 2);
                QString txt = QLocale().toString(ref.date(), QLocale::ShortFormat);
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() - br.width() / 2, barRect.bottom() + d->bottomMargin, txt);
            }

            break;
        }

        case Week:
        {
            int week = ref.date().weekNumber();

            {
                p.save();
                QFont fnt = p.font();
                fnt.setPointSize(fnt.pointSize() - 4);
                p.setFont(fnt);
                p.setPen(subDateColor);
                QString txt = QString::number(week);
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() + ((barRect.width() - br.width()) / 2),
                           barRect.bottom() + br.height(), txt);
                p.restore();
            }

            p.setPen(dateColor);

            if      ((week == 1) || (week == 10) || (week == 20) || (week == 30) || (week == 40) || (week == 50))
            {
                p.drawLine(barRect.left(), barRect.bottom(),
                           barRect.left(), barRect.bottom() + d->bottomMargin / 2);
                QString txt = QLocale().toString(ref.date(), QLocale::ShortFormat);
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);

                if (week != 50)
                {
                    p.drawText(barRect.left() - br.width() / 2, barRect.bottom() + d->bottomMargin, txt);
                }
            }
            else if ((week == 6) || (week == 16) || (week == 26) || (week == 36) || (week == 46))
            {
                p.drawLine(barRect.left(), barRect.bottom(),
                           barRect.left(), barRect.bottom() + d->bottomMargin / 4);
            }

            break;
        }

        case Month:
        {
            {
                p.save();
                QFont fnt = p.font();
                fnt.setPointSize(fnt.pointSize() - 4);
                p.setFont(fnt);
                p.setPen(subDateColor);
                QString txt = QLocale().standaloneMonthName(ref.date().month(), QLocale::ShortFormat);
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() + ((barRect.width() - br.width()) / 2),
                           barRect.bottom() + br.height(), txt);
                p.restore();
            }

            p.setPen(dateColor);

            if      (ref.date().month() == 1)
            {
                p.drawLine(barRect.left(), barRect.bottom(),
                           barRect.left(), barRect.bottom() + d->bottomMargin / 2);
                QString txt = QString::number(ref.date().year());
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() - br.width() / 2, barRect.bottom() + d->bottomMargin, txt);
            }
            else if (ref.date().month() == 7)
            {
                p.drawLine(separatorPosition, barRect.bottom(),
                           separatorPosition, barRect.bottom() + d->bottomMargin / 4);
            }

            break;
        }

        case Year:
        {
            p.setPen(dateColor);

            if      ((ref.date().year() % 10) == 0)
            {
                p.drawLine(barRect.left(), barRect.bottom(),
                           barRect.left(), barRect.bottom() + d->bottomMargin / 2);
                QString txt = QString::number(ref.date().year());
                QRect br    = p.fontMetrics().boundingRect(0, 0, width(), height(), 0, txt);
                p.drawText(barRect.left() - br.width() / 2, barRect.bottom() + d->bottomMargin, txt);
            }
            else if ((ref.date().year() % 5) == 0)
            {
                p.drawLine(separatorPosition, barRect.bottom(),
                           separatorPosition, barRect.bottom() + d->bottomMargin / 4);
            }

            break;
        }
    }
}

void TimeLineWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);

    d->bottomMargin = (int)(p.fontMetrics().height() * 1.5);
    d->barWidth     = p.fontMetrics().horizontalAdvance(QLatin1String("00"));
    d->nbItems      = (int)((width() / 2.0) / (float)d->barWidth);
    d->startPos     = (int)((width() / 2.0) - ((float)(d->barWidth) / 2.0));
    QDateTime     ref;
    int           val, top;
    SelectionMode sel;
    QRect         focusRect, selRect, barRect;
    QBrush        selBrush;
    QColor        dateColor, subDateColor;

    // Date histogram drawing is divided in 2 parts. The current date-time
    // is placed on the center of the view and all dates on right are computed,
    // and in second time, all dates on the left.

    // Draw all dates on the right of ref. date-time.

    ref = d->refDateTime;
    ref.setTime(QTime(0, 0, 0, 0));

    for (int i = 0 ; i < d->nbItems ; ++i)
    {
        val = statForDateTime(ref, sel);
        top = calculateTop(val);

        barRect.setTop(top);
        barRect.setLeft(d->startPos + i * d->barWidth);
        barRect.setBottom(height() - d->bottomMargin);
        barRect.setRight(d->startPos + (i + 1)*d->barWidth);

        if (ref == d->cursorDateTime)
        {
            focusRect = barRect;
        }

        if (ref > d->maxDateTime)
        {
            dateColor = palette().color(QPalette::Active, QPalette::Mid);
        }
        else
        {
            dateColor = palette().color(QPalette::WindowText);
        }

        p.setPen(palette().color(QPalette::WindowText));
        p.fillRect(barRect, QBrush(qApp->palette().color(QPalette::Link)));
        p.drawLine(barRect.topLeft(), barRect.topRight());
        p.drawLine(barRect.topRight(), barRect.bottomRight());
        p.drawLine(barRect.bottomRight(), barRect.bottomLeft());
        p.drawLine(barRect.bottomLeft(), barRect.topLeft());
        p.drawLine(barRect.right(), barRect.bottom(), barRect.right(), barRect.bottom() + 3);
        p.drawLine(barRect.left(),  barRect.bottom(), barRect.left(),  barRect.bottom() + 3);

        if (val)
        {
            if (sel)
            {
                subDateColor = palette().color(QPalette::Active, QPalette::HighlightedText);
            }
            else
            {
                subDateColor = palette().color(QPalette::Active, QPalette::WindowText);
            }
        }
        else
        {
            subDateColor = palette().color(QPalette::Active, QPalette::Mid);
        }

        if ((sel == Selected) || (sel == FuzzySelection))
        {
            selBrush.setColor(qApp->palette().color(QPalette::Highlight));
            selBrush.setStyle(Qt::SolidPattern);

            if (sel == FuzzySelection)
            {
                selBrush.setStyle(Qt::Dense4Pattern);
            }

            selRect.setTop(height() - d->bottomMargin + 1);
            selRect.setLeft(d->startPos + i * d->barWidth);
            selRect.setBottom(height() - d->bottomMargin / 2);
            selRect.setRight(d->startPos + (i + 1)*d->barWidth);
            p.fillRect(selRect, selBrush);

            p.fillRect(barRect, selBrush);
            p.drawLine(barRect.topLeft(), barRect.topRight());
            p.drawLine(barRect.topRight(), barRect.bottomRight());
            p.drawLine(barRect.bottomRight(), barRect.bottomLeft());
            p.drawLine(barRect.bottomLeft(), barRect.topLeft());
            p.drawLine(barRect.right(), barRect.bottom(), barRect.right(), barRect.bottom() + 3);
            p.drawLine(barRect.left(),  barRect.bottom(), barRect.left(),  barRect.bottom() + 3);
        }

        paintItem(p, barRect, ref, barRect.left(), dateColor, subDateColor);

        ref = nextDateTime(ref);
    }

    // Draw all dates on the left of ref. date-time.

    ref = d->refDateTime;
    ref.setTime(QTime(0, 0, 0, 0));
    ref = prevDateTime(ref);

    for (int i = 0 ; i < d->nbItems - 1 ; ++i)
    {
        val = statForDateTime(ref, sel);
        top = calculateTop(val);

        barRect.setTop(top);
        barRect.setRight(d->startPos - i * d->barWidth);
        barRect.setBottom(height() - d->bottomMargin);
        barRect.setLeft(d->startPos - (i + 1)*d->barWidth);

        if (ref == d->cursorDateTime)
        {
            focusRect = barRect;
        }

        if (ref < d->minDateTime)
        {
            dateColor = palette().color(QPalette::Active, QPalette::Mid);
        }
        else
        {
            dateColor = palette().color(QPalette::WindowText);
        }

        p.setPen(palette().color(QPalette::WindowText));
        p.fillRect(barRect, QBrush(qApp->palette().color(QPalette::Link)));
        p.drawLine(barRect.topLeft(), barRect.topRight());
        p.drawLine(barRect.topRight(), barRect.bottomRight());
        p.drawLine(barRect.bottomRight(), barRect.bottomLeft());
        p.drawLine(barRect.bottomLeft(), barRect.topLeft());
        p.drawLine(barRect.right(), barRect.bottom(), barRect.right(), barRect.bottom() + 3);
        p.drawLine(barRect.left(),  barRect.bottom(), barRect.left(),  barRect.bottom() + 3);

        if (val)
        {
            if (sel)
            {
                subDateColor = palette().color(QPalette::Active, QPalette::HighlightedText);
            }
            else
            {
                subDateColor = palette().color(QPalette::Active, QPalette::WindowText);
            }
        }
        else
        {
            subDateColor = palette().color(QPalette::Active, QPalette::Mid);
        }

        if ((sel == Selected) || (sel == FuzzySelection))
        {
            selBrush.setColor(qApp->palette().color(QPalette::Highlight));
            selBrush.setStyle(Qt::SolidPattern);

            if (sel == FuzzySelection)
            {
                selBrush.setStyle(Qt::Dense4Pattern);
            }

            selRect.setTop(height() - d->bottomMargin + 1);
            selRect.setLeft(d->startPos - (i + 1)*d->barWidth);
            selRect.setBottom(height() - d->bottomMargin / 2);
            selRect.setRight(d->startPos - i * d->barWidth);
            p.fillRect(selRect, selBrush);

            p.fillRect(barRect, selBrush);
            p.drawLine(barRect.topLeft(), barRect.topRight());
            p.drawLine(barRect.topRight(), barRect.bottomRight());
            p.drawLine(barRect.bottomRight(), barRect.bottomLeft());
            p.drawLine(barRect.bottomLeft(), barRect.topLeft());
            p.drawLine(barRect.right(), barRect.bottom(), barRect.right(), barRect.bottom() + 3);
            p.drawLine(barRect.left(),  barRect.bottom(), barRect.left(),  barRect.bottom() + 3);
        }

        paintItem(p, barRect, ref, barRect.right(), dateColor, subDateColor);

        ref = prevDateTime(ref);
    }

    // Draw focus rectangle over current date-time.

    if (focusRect.isValid())
    {
        focusRect.setTop(d->topMargin);
        QPoint p1(focusRect.left(), height() - d->bottomMargin);
        QPoint p2(focusRect.right(), height() - d->bottomMargin);
        focusRect.setBottom(focusRect.bottom() + d->bottomMargin / 2);
        d->focusRect = focusRect;

        p.setPen(palette().color(QPalette::Active, QPalette::Shadow));
        p.drawLine(p1.x(), p1.y() + 1, p2.x(), p2.y() + 1);
        p.drawLine(focusRect.topLeft(), focusRect.topRight());
        p.drawLine(focusRect.topRight(), focusRect.bottomRight());
        p.drawLine(focusRect.bottomRight(), focusRect.bottomLeft());
        p.drawLine(focusRect.bottomLeft(), focusRect.topLeft());

        p.setPen(palette().color(QPalette::Active, QPalette::Shadow));
        focusRect.adjust(-1, -1, 1, 1);
        p.setPen(qApp->palette().color(QPalette::HighlightedText));
        p.drawLine(focusRect.topLeft(), focusRect.topRight());
        p.drawLine(focusRect.topRight(), focusRect.bottomRight());
        p.drawLine(focusRect.bottomRight(), focusRect.bottomLeft());
        p.drawLine(focusRect.bottomLeft(), focusRect.topLeft());
        p.drawLine(p1.x() - 1, p1.y(), p2.x() + 1, p2.y());

        focusRect.adjust(-1, -1, 1, 1);
        p.drawLine(focusRect.topLeft(), focusRect.topRight());
        p.drawLine(focusRect.topRight(), focusRect.bottomRight());
        p.drawLine(focusRect.bottomRight(), focusRect.bottomLeft());
        p.drawLine(focusRect.bottomLeft(), focusRect.topLeft());
        p.drawLine(p1.x() - 1, p1.y() - 1, p2.x() + 1, p2.y() - 1);

        focusRect.adjust(-1, -1, 1, 1);
        p.setPen(palette().color(QPalette::Active, QPalette::Shadow));
        p.drawLine(focusRect.topLeft(), focusRect.topRight());
        p.drawLine(focusRect.topRight(), focusRect.bottomRight());
        p.drawLine(focusRect.bottomRight(), focusRect.bottomLeft());
        p.drawLine(focusRect.bottomLeft(), focusRect.topLeft());
        p.drawLine(p1.x(), p1.y() - 2, p2.x(), p2.y() - 2);
    }

    p.end();
}

} // namespace Digikam
