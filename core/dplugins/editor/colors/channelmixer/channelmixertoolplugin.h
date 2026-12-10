/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2018-07-30
 * Description : image editor plugin to mix color channels
 *
 * SPDX-FileCopyrightText: 2018-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "dplugineditor.h"

#define DPLUGIN_IID "org.kde.digikam.plugin.editor.ChannelMixerTool"

using namespace Digikam;

namespace DigikamEditorChannelMixerToolPlugin
{

/**
 * @class ChannelMixerToolPlugin
 * @brief Image Editor plugin to mix color channels.
 *
 * This plugin registers the Channel Mixer tool in the Image Editor
 * Color menu, to mix the Red/Green/Blue color channels of the image
 * being edited.
 */
class ChannelMixerToolPlugin : public DPluginEditor
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID DPLUGIN_IID)
    Q_INTERFACES(Digikam::DPluginEditor)

public:

    /// Standard constructor.
    explicit ChannelMixerToolPlugin(QObject* const parent = nullptr);
    ~ChannelMixerToolPlugin()            override = default;

    QString name()                 const override;
    QString iid()                  const override;
    QIcon   icon()                 const override;
    QString details()              const override;
    QString description()          const override;
    QList<DPluginAuthor> authors() const override;
    QString handbookSection()      const override;
    QString handbookChapter()      const override;
    QString handbookReference()    const override;

    /// Register the tool action in the Image Editor menus.
    void setup(QObject* const)           override;

private Q_SLOTS:

    /// Run the Channel Mixer tool from the Image Editor.
    void slotChannelMixer();
};

} // namespace DigikamEditorChannelMixerToolPlugin
