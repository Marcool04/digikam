/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2009-02-18
 * Description : Channel mixer settings view.
 *
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QWidget>

// Local includes

#include "digikam_export.h"
#include "mixerfilter.h"

class KConfigGroup;

namespace Digikam
{

/**
 * @class MixerSettings
 * @brief Settings widget for the Channel Mixer filter.
 *
 * This widget exposes the Red/Green/Blue output channel selector,
 * the per-channel gain inputs, the Monochrome and Preserve Luminosity
 * options, and the Reset button to revert the current channel gains.
 * It is shared by the Image Editor tool and the Batch Queue Manager tool.
 */
class DIGIKAM_EXPORT MixerSettings : public QWidget
{
    Q_OBJECT

public:

    /**
     * Standard constructor. Creates the settings widget.
     *
     * @param parent The parent widget.
     */
    explicit MixerSettings(QWidget* const parent);

    /// Standard destructor.
    ~MixerSettings() override;

    /**
     * Return the default mixer settings container.
     */
    MixerContainer defaultSettings() const;

    /**
     * Reset the widget to the default mixer settings.
     */
    void resetToDefault();

    /**
     * Return the current mixer settings from the widget.
     */
    MixerContainer settings() const;

    /**
     * Assign mixer settings to the widget.
     * The current output channel selection is preserved.
     *
     * @param settings The mixer settings container to assign.
     */
    void setSettings(const MixerContainer& settings);

    /**
     * Read mixer settings from a configuration group.
     *
     * @param group The configuration group to read from.
     */
    void readSettings(const KConfigGroup& group);

    /**
     * Write mixer settings to a configuration group.
     *
     * @param group The configuration group to write to.
     */
    void writeSettings(KConfigGroup& group);

    /**
     * Load mixer settings from a Gimp gains mixer text file,
     * as selected by the user with a file dialog.
     */
    void loadSettings();

    /**
     * Save mixer settings to a Gimp gains mixer text file,
     * as selected by the user with a file dialog.
     */
    void saveAsSettings();

    /**
     * Return the currently selected output channel:
     * RedChannel, GreenChannel, BlueChannel, or RedChannel in Monochrome mode.
     */
    int currentChannel() const;

Q_SIGNALS:

    /**
     * Signal emitted when any mixer settings value has changed.
     */
    void signalSettingsChanged();

    /**
     * Signal emitted when the Monochrome option has been toggled.
     *
     * @param mono The new Monochrome state.
     */
    void signalMonochromeActived(bool);

    /**
     * Signal emitted when the output channel selection has changed.
     */
    void signalOutChannelChanged();

private:

    /// Update the gain inputs from the current mixer settings and output channel.
    void updateSettingsWidgets();

    /// Update the total percents label from the gain inputs.
    void updateTotalPercents();

private Q_SLOTS:

    /// Reset the gains of the current output channel to default values.
    void slotResetCurrentChannel();

    /// Handle gain input value changes for the current output channel.
    void slotGainsChanged();

    /**
     * Handle the Monochrome option toggle.
     * The output channel is forced to Red when Monochrome is enabled.
     *
     * @param mono The new Monochrome state.
     */
    void slotMonochromeActived(bool);

    /**
     * Handle the Preserve Luminosity option toggle.
     *
     * @param lum The new Preserve Luminosity state.
     */
    void slotLuminosityChanged(bool);

    /// Handle the output channel combo-box selection.
    void slotOutChannelChanged();

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
