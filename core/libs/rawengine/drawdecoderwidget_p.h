/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * date        : 2006-09-13
 * Description : Raw Decoder settings widget
 *
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2011 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2007-2008 by Guillaume Castagnino <casta at xwing dot info>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "drawdecoderwidget.h"

// C++ includes

#include <cmath>

// Qt includes

#include <QCheckBox>
#include <QLabel>
#include <QWhatsThis>
#include <QGridLayout>
#include <QApplication>
#include <QStyle>
#include <QIcon>

// KDE includes

#include <kconfiggroup.h>
#include <klocalizedstring.h>

// Local includes

#include "digikam_globals.h"
#include "drawdecoder.h"
#include "dnuminput.h"
#include "dcombobox.h"
#include "digikam_debug.h"

namespace Digikam
{

class Q_DECL_HIDDEN DRawDecoderWidget::Private
{
public:

    Private() = default;

    /**
     * Convert Exposure correction shift E.V value from GUI to Linear value needs by libraw decoder.
     */
    double shiftExpoFromEvToLinear(double ev) const
    {
        // From GUI : -2.0EV => 0.25
        //            +3.0EV => 8.00
        return (1.55 * ev + 3.35);
    }

    /**
     * Convert Exposure correction shift Linear value from liraw decoder to E.V value needs by GUI.
     */
    double shiftExpoFromLinearToEv(double lin) const
    {
        // From GUI : 0.25 => -2.0EV
        //            8.00 => +3.0EV
        return ((lin - 3.35) / 1.55);
    }

public:

    QWidget*         demosaicingSettings                = nullptr;
    QWidget*         whiteBalanceSettings               = nullptr;
    QWidget*         correctionsSettings                = nullptr;
    QWidget*         colormanSettings                   = nullptr;

    QLabel*          whiteBalanceLabel                  = nullptr;
    QLabel*          customWhiteBalanceLabel            = nullptr;
    QLabel*          customWhiteBalanceGreenLabel       = nullptr;
    QLabel*          brightnessLabel                    = nullptr;
    QLabel*          RAWQualityLabel                    = nullptr;
    QLabel*          NRLabel1                           = nullptr;
    QLabel*          unclipColorLabel                   = nullptr;
    QLabel*          reconstructLabel                   = nullptr;
    QLabel*          inputColorSpaceLabel               = nullptr;
    QLabel*          outputColorSpaceLabel              = nullptr;
    QLabel*          medianFilterPassesLabel            = nullptr;
    QLabel*          noiseReductionLabel                = nullptr;
    QLabel*          expoCorrectionShiftLabel           = nullptr;
    QLabel*          expoCorrectionHighlightLabel       = nullptr;

    QCheckBox*       blackPointCheckBox                 = nullptr;
    QCheckBox*       whitePointCheckBox                 = nullptr;
    QCheckBox*       sixteenBitsImage                   = nullptr;
    QCheckBox*       autoBrightnessBox                  = nullptr;
    QCheckBox*       fourColorCheckBox                  = nullptr;
    QCheckBox*       dontStretchPixelsCheckBox          = nullptr;
    QCheckBox*       fixColorsHighlightsBox             = nullptr;
    QCheckBox*       refineInterpolationBox             = nullptr;
    QCheckBox*       expoCorrectionBox                  = nullptr;

    DFileSelector*   inIccUrlEdit                       = nullptr;
    DFileSelector*   outIccUrlEdit                      = nullptr;

    DComboBox*       noiseReductionComboBox             = nullptr;
    DComboBox*       whiteBalanceComboBox               = nullptr;
    DComboBox*       RAWQualityComboBox                 = nullptr;
    DComboBox*       unclipColorComboBox                = nullptr;
    DComboBox*       inputColorSpaceComboBox            = nullptr;
    DComboBox*       outputColorSpaceComboBox           = nullptr;

    DIntNumInput*    customWhiteBalanceSpinBox          = nullptr;
    DIntNumInput*    reconstructSpinBox                 = nullptr;
    DIntNumInput*    blackPointSpinBox                  = nullptr;
    DIntNumInput*    whitePointSpinBox                  = nullptr;
    DIntNumInput*    NRSpinBox1                         = nullptr;
    DIntNumInput*    medianFilterPassesSpinBox          = nullptr;

    DDoubleNumInput* customWhiteBalanceGreenSpinBox     = nullptr;
    DDoubleNumInput* brightnessSpinBox                  = nullptr;
    DDoubleNumInput* expoCorrectionShiftSpinBox         = nullptr;
    DDoubleNumInput* expoCorrectionHighlightSpinBox     = nullptr;

    const QString OPTIONFIXCOLORSHIGHLIGHTSENTRY        = QLatin1String("FixColorsHighlights");
    const QString OPTIONDECODESIXTEENBITENTRY           = QLatin1String("SixteenBitsImage");
    const QString OPTIONWHITEBALANCEENTRY               = QLatin1String("White Balance");
    const QString OPTIONCUSTOMWHITEBALANCEENTRY         = QLatin1String("Custom White Balance");
    const QString OPTIONCUSTOMWBGREENENTRY              = QLatin1String("Custom White Balance Green");
    const QString OPTIONFOURCOLORRGBENTRY               = QLatin1String("Four Color RGB");
    const QString OPTIONUNCLIPCOLORSENTRY               = QLatin1String("Unclip Color");
    const QString OPTIONDONTSTRETCHPIXELSSENTRY         = QLatin1String("Dont Stretch Pixels");        // krazy:exclude=spelling
    const QString OPTIONMEDIANFILTERPASSESENTRY         = QLatin1String("Median Filter Passes");       // krazy:exclude=spelling
    const QString OPTIONNOISEREDUCTIONTYPEENTRY         = QLatin1String("Noise Reduction Type");
    const QString OPTIONNOISEREDUCTIONTHRESHOLDENTRY    = QLatin1String("Noise Reduction Threshold");
    const QString OPTIONAUTOBRIGHTNESSENTRY             = QLatin1String("AutoBrightness");
    const QString OPTIONDECODINGQUALITYENTRY            = QLatin1String("Decoding Quality");
    const QString OPTIONINPUTCOLORSPACEENTRY            = QLatin1String("Input Color Space");
    const QString OPTIONOUTPUTCOLORSPACEENTRY           = QLatin1String("Output Color Space");
    const QString OPTIONINPUTCOLORPROFILEENTRY          = QLatin1String("Input Color Profile");
    const QString OPTIONOUTPUTCOLORPROFILEENTRY         = QLatin1String("Output Color Profile");
    const QString OPTIONBRIGHTNESSMULTIPLIERENTRY       = QLatin1String("Brightness Multiplier");
    const QString OPTIONUSEBLACKPOINTENTRY              = QLatin1String("Use Black Point");
    const QString OPTIONBLACKPOINTENTRY                 = QLatin1String("Black Point");
    const QString OPTIONUSEWHITEPOINTENTRY              = QLatin1String("Use White Point");
    const QString OPTIONWHITEPOINTENTRY                 = QLatin1String("White Point");

    // -- Extended demosaicing settings ----------------------------------------------------------

    const QString OPTIONDCBITERATIONSENTRY              = QLatin1String("Dcb Iterations");
    const QString OPTIONDCBENHANCEFLENTRY               = QLatin1String("Dcb Enhance Filter");
    const QString OPTIONEXPOCORRECTIONENTRY             = QLatin1String("Expo Correction");
    const QString OPTIONEXPOCORRECTIONSHIFTENTRY        = QLatin1String("Expo Correction Shift");
    const QString OPTIONEXPOCORRECTIONHIGHLIGHTENTRY    = QLatin1String("Expo Correction Highlight");
};

} // NameSpace Digikam
