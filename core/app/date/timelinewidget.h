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

// Qt includes

#include <QString>
#include <QWidget>
#include <QDateTime>
#include <QPaintEvent>
#include <QWheelEvent>
#include <QMouseEvent>

// Local includes

#include "searchmodificationhelper.h"

namespace Digikam
{

/**
 * @brief A widget to display date and time statistics of pictures as an histogram.
 *
 * TimeLineWidget shows a scrollable histogram of items count by Day, Week,
 * Month, or Year, centered on a reference date-time. The user can select
 * date ranges interactively with the mouse or the keyboard, and the widget
 * reports the resulting date ranges to perform database queries.
 *
 * The internal state is held in a Private container (PIMPL, see
 * timelinewidget_p.h), and the implementation is split across several .cpp
 * files grouped by feature: timelinewidget.cpp (life-cycle and date-time
 * handling), timelinewidget_nav.cpp (dates statistics map and navigation),
 * timelinewidget_painting.cpp (widget rendering), timelinewidget_events.cpp
 * (user events handling), and timelinewidget_selection.cpp (selection
 * management).
 */
class TimeLineWidget : public QWidget
{
    Q_OBJECT

public:

    /**
     * @brief The time unit used to compute and display the histogram.
     */
    enum TimeUnit
    {
        Day = 0,          ///< Histogram item is a single day.
        Week,             ///< Histogram item is a week.
        Month,            ///< Histogram item is a month.
        Year              ///< Histogram item is a year.
    };

    enum SelectionMode
    {
        Unselected = 0,    ///< No selection.
        FuzzySelection,    ///< Partially selected.
        Selected           ///< Fully selected.
    };

    enum ScaleMode
    {
        LinScale = 0,      ///< Linear scale.
        LogScale           ///< Logarithmic scale.
    };

public:

    /** @brief Constructor. Create the time-line widget.
     *
     * @param parent the parent widget.
     */
    explicit TimeLineWidget(QWidget* const parent = nullptr);

    /** @brief Destructor. */
    ~TimeLineWidget()                               override;

    /** @brief Set the time unit used to display the histogram. */
    void      setTimeUnit(TimeUnit timeUnit);
    /** @brief Return the time unit currently used to display the histogram. */
    TimeUnit  timeUnit()                                                        const;

    /** @brief Set the scale mode used to render the histogram bars. */
    void      setScaleMode(ScaleMode scaleMode);
    /** @brief Return the scale mode currently used to render the histogram bars. */
    ScaleMode scaleMode()                                                       const;

    /** @brief Set the date-time where the cursor is placed. */
    void      setCursorDateTime(const QDateTime& dateTime);
    /** @brief Return the current cursor date-time. */
    QDateTime cursorDateTime()                                                  const;

    /** @brief Fill the infoDate string with the human-readable cursor date label,
     *         and return the items count of the cursor date-time.
     *
     * @param infoDate a string reference filled with the formatted date label.
     */
    int       cursorInfo(QString& infoDate)                                     const;

    /**
     * @return A list of Date-Range based on selection performed on days-map
     */
    DateRangeList selectedDateRange(int& totalCount)                            const;
    void          setSelectedDateRange(const DateRangeList& list);

    /** @brief Return the total count of time units between the histogram bounds. */
    int  totalIndex()                                                           const;
    /** @brief Return the index of the reference date-time in the histogram. */
    int  indexForRefDateTime()                                                  const;
    /** @brief Return the index of the cursor date-time in the histogram. */
    int  indexForCursorDateTime()                                               const;
    /** @brief Move the histogram reference date-time to the given index. */
    void setCurrentIndex(int index);

Q_SIGNALS:

    /** @brief Emitted when the cursor position has changed. */
    void signalCursorPositionChanged();
    /** @brief Emitted when the selection performed by the user has changed. */
    void signalSelectionChanged();
    /** @brief Emitted when the histogram reference date-time has changed. */
    void signalRefDateTimeChanged();
    /** @brief Emitted when the dates statistics map has been updated. */
    void signalDateMapChanged();

public Q_SLOTS:

    /** @brief Update the histogram statistics from a map of items counts by date-time. */
    void slotDatesMap(const QMap<QDateTime, int>&);
    /** @brief Move the histogram reference to the previous time unit. */
    void slotPrevious();
    /** @brief Move the histogram reference to the next time unit. */
    void slotNext();
    /** @brief Move the histogram reference backward by a bunch of time units. */
    void slotBackward();
    /** @brief Move the histogram reference forward by a bunch of time units. */
    void slotForward();
    /** @brief Clear the current selection and refresh the widget. */
    void slotResetSelection();

private Q_SLOTS:

    /** @brief Refresh the widget rendering after the application theme has changed. */
    void slotThemeChanged();

private:

    /** @brief Return the date-time located one time unit before the given date-time. */
    QDateTime     prevDateTime(const QDateTime& dt)                             const;
    /** @brief Return the date-time located one time unit after the given date-time. */
    QDateTime     nextDateTime(const QDateTime& dt)                             const;

    /** @brief Return the average number of days covered by the current time unit. */
    double        daysOfTimeUnit()                                              const;

    /** @brief Return the maximum items count for the current time unit. */
    int           maxCount()                                                    const;
    /** @brief Convert a date-time to the corresponding histogram index. */
    int           indexForDateTime(const QDateTime& date)                       const;
    /** @brief Return the items count of the given date-time, and its selection status. */
    int           statForDateTime(const QDateTime& dt, SelectionMode& selected) const;
    /** @brief Set the histogram reference date-time, centered in the middle of the view. */
    void          setRefDateTime(const QDateTime& dateTime);

    /** @brief Reimplemented to render the dates histogram. */
    void          paintEvent(QPaintEvent*)          override;
    /** @brief Reimplemented to scroll the histogram with the mouse wheel. */
    void          wheelEvent(QWheelEvent*)          override;

    /** @brief Reimplemented to handle the selection with the mouse. */
    void          mousePressEvent(QMouseEvent*)     override;
    /** @brief Reimplemented to handle the selection range while the mouse moves. */
    void          mouseMoveEvent(QMouseEvent*)      override;
    /** @brief Reimplemented to dispatch the selection changes when the mouse is released. */
    void          mouseReleaseEvent(QMouseEvent*)   override;

    /** @brief Reimplemented to handle the selection with the keyboard. */
    void          keyPressEvent(QKeyEvent *e)       override;
    /** @brief Reimplemented to dispatch the selection changes when a key is released. */
    void          keyReleaseEvent(QKeyEvent *)      override;
    /** @brief Scroll the histogram contents when the focus rectangle reaches the widget bounds. */
    void          keyScroll(bool isScrollNext);

    /** @brief Convert a widget point to the date-time bar under the mouse. */
    QDateTime     dateTimeForPoint(const QPoint& pt,
                                   bool& isOnSelectionArea);
    /** @brief Return the first day of a week, taking care about weeks shared between 2 years. */
    QDateTime     firstDayOfWeek(int year, int weekNumber)                      const;

    /** @brief Clear the selection status of all statistics maps. */
    void          resetSelection();
    /** @brief Set the selection status of the time unit containing the given date-time. */
    void          setDateTimeSelected(const QDateTime& dt,
                                      SelectionMode selected);
    /** @brief Set the selection status of all days between the given date-times. */
    void          setDaysRangeSelection(const QDateTime& dts,
                                        const QDateTime& dte,
                                        SelectionMode selected);
    /** @brief Return the global selection status of all days between the given date-times. */
    SelectionMode checkSelectionForDaysRange(const QDateTime& dts,
                                             const QDateTime& dte)              const;
    /** @brief Refresh the selection status of the weeks covered by the given date-times range. */
    void          updateWeekSelection(const QDateTime& dts,
                                      const QDateTime& dte);
    /** @brief Refresh the selection status of the months covered by the given date-times range. */
    void          updateMonthSelection(const QDateTime& dts,
                                       const QDateTime& dte);
    /** @brief Refresh the selection status of the years covered by the given date-times range. */
    void          updateYearSelection(const QDateTime& dts,
                                       const QDateTime& dte);
    /** @brief Refresh the selection status of weeks, months, and years from the days selection. */
    void          updateAllSelection();

    /**
     * @brief Helper methods for painting
     */
    int           calculateTop(int& val)                                        const;
    void          paintItem(QPainter& p,
                            const QRect& barRect,
                            const QDateTime& ref,
                            const int& separatorPosition,
                            const QColor& dateColor,
                            const QColor& subDateColor);

    /** @brief Set the current selection range from the selection start to the given date-time. */
    void          handleSelectionRange(const QDateTime& selEndDateTime);

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
