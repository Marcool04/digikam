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

// Qt includes

#include <QString>

// Local includes

#include "drawdecodersettings.h"
#include "dlayoutbox.h"
#include "dexpanderbox.h"
#include "dfileselector.h"
#include "digikam_export.h"

class KConfigGroup;

namespace Digikam
{

/**
 * Widget to configure the RAW decoding settings used by the libraw engine.
 */
class DIGIKAM_EXPORT DRawDecoderWidget : public DExpanderBox
{
    Q_OBJECT

public:

    /**
     * Options to enable optional settings in the widget.
     */
    enum AdvancedSettingsOptions
    {
        /**
         * Show the 16 bits color depth option.
         */
        SIXTEENBITS      = 0x00000001,
        /**
         * Show the color management settings panel.
         */
        COLORSPACE       = 0x00000002,
        /**
         * Show the post-processing brightness settings.
         */
        POSTPROCESSING   = 0x00000004,
        /**
         * Show the black and white point settings.
         */
        BLACKWHITEPOINTS = 0x00000008
    };

    /**
     * Index of the settings panels hosted in the widget.
     */
    enum SettingsTabs
    {
        /**
         * The demosaicing settings panel.
         */
        DEMOSAICING = 0,
        /**
         * The white balance settings panel.
         */
        WHITEBALANCE,
        /**
         * The corrections settings panel.
         */
        CORRECTIONS,
        /**
         * The color management settings panel.
         */
        COLORMANAGEMENT
    };

public:

    /**
     * @brief The widget to host the Raw Decoder settings
     * @param parent the parent widget instance
     * @param advSettings the default value is COLORSPACE
     */
    explicit DRawDecoderWidget(QWidget* const parent, int advSettings = COLORSPACE);
    /**
     * Destroys the widget.
     */
    ~DRawDecoderWidget()                        override;

    /**
     * Return the file selector widget for the custom input ICC profile.
     */
    DFileSelector* inputProfileUrlEdit()  const;
    /**
     * Return the file selector widget for the custom output ICC profile.
     */
    DFileSelector* outputProfileUrlEdit() const;

    /**
     * Build the widget contents with the given advanced settings options.
     */
    void setup(int advSettings);

    /**
     * Enable or disable the brightness settings in the widget.
     */
    void setEnabledBrightnessSettings(bool b);
    /**
     * Return true if the brightness settings are enabled.
     */
    bool brightnessSettingsIsEnabled()    const;

    /**
     * Adjust the widget minimum width to the widest hosted panel.
     */
    void updateMinimumWidth();

    /**
     * Reset all settings to default values.
     */
    void resetToDefault();

    /**
     * Set the widget contents with the given decoding settings.
     */
    void setSettings(const DRawDecoderSettings& settings);
    /**
     * Return the decoding settings from the widget contents.
     */
    DRawDecoderSettings settings()        const;

    /**
     * Read the widget settings from the configuration group.
     */
    void readSettings(KConfigGroup& group)      override;
    /**
     * Write the widget settings to the configuration group.
     */
    void writeSettings(KConfigGroup& group)     override;

    /**
     * Read the given decoding settings from the configuration group.
     */
    static void readSettings(DRawDecoderSettings& setting, const KConfigGroup& group);
    /**
     * Write the given decoding settings to the configuration group.
     */
    static void writeSettings(const DRawDecoderSettings& setting, KConfigGroup& group);

Q_SIGNALS:

    /**
     * Signal emitted when the 16 bits color depth option is toggled.
     */
    void signalSixteenBitsImageToggled(bool);
    /**
     * Signal emitted when any setting in the widget has changed.
     */
    void signalSettingsChanged();

private Q_SLOTS:

    void slotWhiteBalanceToggled(int);
    void slotsixteenBitsImageToggled(bool);
    void slotUnclipColorActivated(int);
    void slotNoiseReductionChanged(int);
    void slotExposureCorrectionToggled(bool);
    void slotInputColorSpaceChanged(int);
    void slotOutputColorSpaceChanged(int);
    void slotRAWQualityChanged(int);
    void slotExpoCorrectionShiftChanged(double);

private:

    class Private;
    Private* const d = nullptr;
};

} // NameSpace Digikam
