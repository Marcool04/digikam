/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-23
 * Description : Dialog to select which properties to paste
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QDialog>

// Local includes

#include "digikam_export.h"

namespace Digikam
{

class DIGIKAM_GUI_EXPORT ItemPropertiesPasteDialog : public QDialog
{
    Q_OBJECT

public:

    class PasteOptions
    {
    public:

        bool pasteRating            = false;
        bool pasteLabels            = false;
        bool pasteDateTime          = false;
        bool pasteTags              = false;
        bool pasteTitlesAndComments = false;
        bool pasteTemplate          = false;

    public:

        bool hasAny() const
        {
            return (
                    pasteRating            ||
                    pasteLabels            ||
                    pasteDateTime          ||
                    pasteTags              ||
                    pasteTitlesAndComments ||
                    pasteTemplate
                   );
        }
    };

public:

    explicit ItemPropertiesPasteDialog(QWidget* const parent = nullptr);
    ~ItemPropertiesPasteDialog() override;

    void setTargetInfo(int targetCount, const QString& destinationName = QString());

    PasteOptions options() const;

private Q_SLOTS:

    void slotSelectionChanged();
    void slotSelectAll();
    void slotSelectNone();
    void slotInvertSelection();
    void slotHelp();

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
