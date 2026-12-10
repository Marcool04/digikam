/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2005-02-26
 * Description : image channels mixer.
 *
 * SPDX-FileCopyrightText: 2005-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "editortool.h"

using namespace Digikam;

namespace DigikamEditorChannelMixerToolPlugin
{

/**
 * @class ChannelMixerTool
 * @brief Image Editor tool to mix color channels.
 *
 * This tool uses the MixerFilter implementation and the MixerSettings widget
 * to mix the Red/Green/Blue color channels of the edited image,
 * with Monochrome and Preserve Luminosity options.
 */
class ChannelMixerTool : public EditorToolThreaded
{
    Q_OBJECT

public:

    /// Standard constructor.
    explicit ChannelMixerTool(QObject* const parent);
    ~ChannelMixerTool()         override;

private:

    /// Read the tool settings from the configuration file.
    void readSettings()         override;

    /// Write the tool settings to the configuration file.
    void writeSettings()        override;

    /// Prepare the filter settings for the preview rendering.
    void preparePreview()       override;

    /// Prepare the filter settings for the final rendering.
    void prepareFinal()         override;

    /// Render the preview image in the tool view.
    void setPreviewImage()      override;

    /// Render the final image with the filter applied.
    void setFinalImage()        override;

    /// Update the settings widget from the tool settings.
    void updateSettingsWidgets();

private Q_SLOTS:

    /// Reset the tool settings to default values.
    void slotResetSettings()    override;

    /// Save the tool settings to a Gimp gains mixer text file.
    void slotSaveAsSettings()   override;

    /// Load the tool settings from a Gimp gains mixer text file.
    void slotLoadSettings()    override;

    /// Handle output channel selection changes from the settings widget.
    void slotOutChannelChanged();

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace DigikamEditorChannelMixerToolPlugin
