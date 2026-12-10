/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2010-02-19
 * Description : Channel Mixer batch tool.
 *
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "batchtool.h"
#include "mixersettings.h"

using namespace Digikam;

namespace DigikamBqmChannelMixerPlugin
{

/**
 * @class ChannelMixer
 * @brief Batch Queue Manager tool to mix color channels.
 *
 * This tool uses the MixerFilter implementation and the MixerSettings widget
 * to mix the Red/Green/Blue color channels of batch-processed images,
 * with Monochrome and Preserve Luminosity options.
 */
class ChannelMixer : public BatchTool
{
    Q_OBJECT

public:

    /// Standard constructor.
    explicit ChannelMixer(QObject* const parent = nullptr);
    ~ChannelMixer()                                         override = default;

    /// Return the default settings of the batch tool.
    BatchToolSettings defaultSettings()                     override;

    /// Create a new instance of the batch tool.
    BatchTool* clone(QObject* const parent = nullptr) const override;

    /// Create the settings widget of the batch tool.
    void registerSettingsWidget()                           override;

private:

    /// Apply the filter to the current image in the batch queue.
    bool toolOperations()                                   override;

private Q_SLOTS:

    /// Re-assign the batch tool settings to the settings widget.
    void slotAssignSettings2Widget()                        override;

    /// Handle settings changes from the settings widget.
    void slotSettingsChanged()                              override;

private:

    MixerSettings* m_settingsView = nullptr;
};

} // namespace DigikamBqmChannelMixerPlugin
