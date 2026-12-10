/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures - user events handling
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

void TimeLineWidget::wheelEvent(QWheelEvent* e)
{
    if (e->angleDelta().y() < 0)
    {
        if (e->modifiers() & Qt::ShiftModifier)
        {
            slotForward();
        }
        else
        {
            slotNext();
        }
    }

    if (e->angleDelta().y() > 0)
    {
        if (e->modifiers() & Qt::ShiftModifier)
        {
            slotBackward();
        }
        else
        {
            slotPrevious();
        }
    }
}

void TimeLineWidget::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton)
    {
        QPoint pt(e->position().toPoint().x(), e->position().toPoint().y());

        bool ctrlPressed    = e->modifiers() & Qt::ControlModifier;
        bool shiftPressed   = e->modifiers() & Qt::ShiftModifier;
        QDateTime ref       = dateTimeForPoint(pt, d->selMouseEvent);

        if (d->selMouseEvent)
        {
            if (!ctrlPressed && !shiftPressed)
            {
                resetSelection();
            }

            setDateTimeSelected(ref, Selected);

            if (!shiftPressed)
            {
                d->selStartDateTime = ref;
                d->selMinDateTime   = ref;
                d->selMaxDateTime   = ref;
            }
            else
            {
                bool sel;
                QDateTime selEndDateTime = dateTimeForPoint(pt, sel);
                setCursorDateTime(selEndDateTime);
                handleSelectionRange(selEndDateTime);
            }
        }

        if (!ref.isNull())
        {
            setCursorDateTime(ref);
        }

        d->validMouseEvent = true;
        setFocus();
        update();
    }
}

void TimeLineWidget::mouseMoveEvent(QMouseEvent* e)
{
    // Set cursor shape to indicate selection area

    QRect selectionArea;
    selectionArea.setTop(d->topMargin);
    selectionArea.setLeft(0);
    selectionArea.setBottom(height());
    selectionArea.setRight(width());

    bool      sel;
    QDateTime selEndDateTime;

    if (selectionArea.contains(e->pos()))
    {
        SelectionMode unused;
        selEndDateTime          = dateTimeForPoint(e->pos(), sel);
        bool hasSelectableDates = statForDateTime(selEndDateTime, unused);

        if (hasSelectableDates)
        {
            setCursor(Qt::PointingHandCursor);
        }
        else
        {
            unsetCursor();
        }
    }
    else
    {
        unsetCursor();
    }

    // handle move event

    if (d->validMouseEvent == true)
    {
        QPoint pt(e->position().toPoint().x(), e->position().toPoint().y());

        if (selEndDateTime.isNull())
        {
            selEndDateTime = dateTimeForPoint(pt, sel);
        }

        setCursorDateTime(selEndDateTime);

        handleSelectionRange(selEndDateTime);
        update();
    }
}

void TimeLineWidget::mouseReleaseEvent(QMouseEvent*)
{
    d->validMouseEvent = false;
    d->slotNextTimer->stop();
    d->slotPreviousTimer->stop();

    // Only dispatch changes about selection when user release mouse selection
    // to prevent multiple queries on database.

    if (d->selMouseEvent)
    {
        updateAllSelection();

        Q_EMIT signalSelectionChanged();
    }

    d->selMouseEvent = false;
}

void TimeLineWidget::keyPressEvent(QKeyEvent *e)
{
    QDateTime ref       = d->cursorDateTime;
    bool isScrollNext;

    bool ctrlPressed    = e->modifiers() & Qt::ControlModifier;
    bool shiftPressed   = e->modifiers() & Qt::ShiftModifier;

    if (!ctrlPressed && !shiftPressed)
    {
        resetSelection();
    }

    if (!shiftPressed)
    {
        d->selStartDateTime = ref;
        d->selMinDateTime   = ref;
        d->selMaxDateTime   = ref;
    }

    update();

    switch (e->key())
    {
        case Qt::Key_J:
        {
            QDateTime dt = prevDateTime(ref);
            setDateTimeSelected(dt, Selected);

            isScrollNext = false;
            keyScroll(isScrollNext);

            ref          = nextDateTime(ref);

            if (!dt.isNull())
            {
                setCursorDateTime(dt);
            }

            break;
        }

        case Qt::Key_K:
        {
            QDateTime dt = nextDateTime(ref);

            setDateTimeSelected(dt, Selected);

            isScrollNext = true;
            keyScroll(isScrollNext); // passed true to scroll to the next item.

            ref = prevDateTime(ref);

            if (!dt.isNull())
            {
                setCursorDateTime(dt);
            }

            break;
        }

        default:
        {
            e->ignore();
            break;
        }
    }
}

void TimeLineWidget::keyReleaseEvent(QKeyEvent *)
{
    updateAllSelection();

    Q_EMIT signalSelectionChanged();

    update();
}

void TimeLineWidget::keyScroll(bool isScrollNext)
{
    QScreen* screen = qApp->primaryScreen();

    if (QWidget* const widget = nativeParentWidget())
    {
        if (QWindow* const window = widget->windowHandle())
        {
            screen = window->screen();
        }
    }

    QRect barRect;
    QRect deskRect  = screen->geometry();
    int items       = deskRect.width() / d->barWidth;

    d->nbItems      = (int)((width() / 2.0) / (float)d->barWidth);
    d->startPos     = (int)((width() / 2.0) - ((float)(d->barWidth) / 2.0));

    if (isScrollNext)
    {
        barRect.setTop(0);
        barRect.setBottom(height() - d->bottomMargin + 1);

        for (int i = 0 ; i < items ; ++i)
        {
            barRect.setLeft(d->startPos  + i       * d->barWidth);
            barRect.setRight(d->startPos + (i + 1) * d->barWidth);

            if (barRect.intersects(d->focusRect) && (i >= d->nbItems))
            {
                // Scroll to the next item. Because the focus rect is outside the visible area.

                slotNext();
                break;
            }
        }
    }
    else
    {
        barRect.setTop(0);
        barRect.setBottom(height() - d->bottomMargin + 1);

        for (int i = 0 ; i < items ; ++i)
        {
            barRect.setRight(d->startPos - i       * d->barWidth);
            barRect.setLeft(d->startPos  - (i + 1) * d->barWidth);

            if (barRect.intersects(d->focusRect) && (i >= (d->nbItems - 1)))
            {
                // Scroll to the previous item. Because the focus rect is outside the visible area.

                slotPrevious();
                break;
            }
        }
    }
}

QDateTime TimeLineWidget::dateTimeForPoint(const QPoint& pt, bool& isOnSelectionArea)
{
    QRect barRect;
    isOnSelectionArea = false;

    // Check on the right of reference date.

    QDateTime ref     = d->refDateTime;
    ref.setTime(QTime(0, 0, 0, 0));

    QScreen* screen   = qApp->primaryScreen();

    if (QWidget* const widget = nativeParentWidget())
    {
        if (QWindow* const window = widget->windowHandle())
        {
            screen = window->screen();
        }
    }

    QRect deskRect = screen->geometry();
    int items      = deskRect.width() / d->barWidth;

    for (int i = 0 ; i < items ; ++i)
    {
        barRect.setTop(0);
        barRect.setLeft(d->startPos + i * d->barWidth);
        barRect.setBottom(height() - d->bottomMargin + 1);
        barRect.setRight(d->startPos + (i + 1)*d->barWidth);

        if (barRect.contains(pt))
        {
            isOnSelectionArea = true;

            if (i >= d->nbItems)
            {
                // Point is outside visible widget area. We scrolling widget contents.

                if (d->validMouseEvent)
                {
                    d->slotNextTimer->start();
                }
            }
            else
            {
                d->slotNextTimer->stop();
            }

            return ref;
        }

        ref = nextDateTime(ref);
    }

    // Check on the left of reference date.

    ref = d->refDateTime;
    ref.setTime(QTime(0, 0, 0, 0));
    ref = prevDateTime(ref);

    for (int i = 0 ; i < items ; ++i)
    {
        barRect.setTop(0);
        barRect.setRight(d->startPos - i * d->barWidth);
        barRect.setBottom(height() - d->bottomMargin + 1);
        barRect.setLeft(d->startPos - (i + 1)*d->barWidth);

        if (barRect.contains(pt))
        {
            isOnSelectionArea = true;

            if (i >= (d->nbItems - 1))
            {
                // Point is outside visible widget area. We scrolling widget contents.

                if (d->validMouseEvent)
                {
                    d->slotPreviousTimer->start();
                }
            }
            else
            {
                d->slotPreviousTimer->stop();
            }

            return ref;
        }

        ref = prevDateTime(ref);
    }

    return QDateTime();
}

} // namespace Digikam
