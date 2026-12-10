/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-12-08
 * Description : a widget to display date and time statistics of pictures
 *
 * SPDX-FileCopyrightText: 2007-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2011-2012 by Andi Clemens <andi dot clemens at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

#include "timelinewidget.h"

// C++ includes

#include <cmath>

// Qt includes

#include <QApplication>
#include <QPainter>
#include <QScreen>
#include <QWindow>
#include <QLocale>
#include <QPixmap>
#include <QTimer>
#include <QDate>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "thememanager.h"
#include "digikam_globals.h"

namespace Digikam
{

class Q_DECL_HIDDEN TimeLineWidget::Private
{

public :

    typedef QPair<int, int>                           YearRefPair; ///< Year + a reference association (Month or week or day)
    typedef QPair<int, TimeLineWidget::SelectionMode> StatPair;    ///< Statistic value + selection status.

public:

    Private() = default;

public:

    bool                         validMouseEvent    = false;   ///< Current mouse enter event is valid to set cursor position or selection.
    bool                         selMouseEvent      = false;   ///< Current mouse enter event is about to make a selection.

    int                          maxCountByDay      = 1;
    int                          maxCountByWeek     = 1;
    int                          maxCountByMonth    = 1;
    int                          maxCountByYear     = 1;
    int                          topMargin          = 3;
    int                          bottomMargin       = 20;
    int                          barWidth           = 20;
    int                          nbItems            = 10;
    int                          startPos           = 96;

    QDateTime                    refDateTime;       ///< Reference date-time used to draw histogram from middle of widget.
    QDateTime                    cursorDateTime;    ///< Current date-time used to draw focus cursor.
    QDateTime                    minDateTime;       ///< Higher date on histogram.
    QDateTime                    maxDateTime;       ///< Lower date on histogram.
    QDateTime                    selStartDateTime;
    QDateTime                    selMinDateTime;    ///< Lower date available on histogram.
    QDateTime                    selMaxDateTime;    ///< Higher date available on histogram.

    QTimer*                      slotNextTimer      = nullptr;
    QTimer*                      slotPreviousTimer  = nullptr;

    QPixmap                      pixmap;            ///< Used for widget double buffering.

    QRect                        focusRect;

    QMap<YearRefPair, StatPair>  dayStatMap;        ///< Store Days  count statistics.
    QMap<YearRefPair, StatPair>  weekStatMap;       ///< Store Weeks count statistics.
    QMap<YearRefPair, StatPair>  monthStatMap;      ///< Store Month count statistics.
    QMap<int,         StatPair>  yearStatMap;       ///< Store Years count statistics.

    TimeLineWidget::TimeUnit     timeUnit           = TimeLineWidget::Month;
    TimeLineWidget::ScaleMode    scaleMode          = TimeLineWidget::LinScale;
};

} // namespace Digikam
