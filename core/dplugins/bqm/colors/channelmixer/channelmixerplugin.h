/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2018-07-30
 * Description : a BQM plugin to mix color channels
 *
 * SPDX-FileCopyrightText: 2018-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "dpluginbqm.h"

#define DPLUGIN_IID "org.kde.digikam.plugin.bqm.ChannelMixer"

using namespace Digikam;

namespace DigikamBqmChannelMixerPlugin
{

/**
 * @class ChannelMixerPlugin
 * @brief Batch Queue Manager plugin to mix color channels.
 *
 * This plugin registers the Channel Mixer as a Batch Queue Manager tool,
 * to mix the Red/Green/Blue color channels of batch-processed images.
 */
class ChannelMixerPlugin : public DPluginBqm
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID DPLUGIN_IID)
    Q_INTERFACES(Digikam::DPluginBqm)

public:

    /// Standard constructor.
    explicit ChannelMixerPlugin(QObject* const parent = nullptr);
    ~ChannelMixerPlugin()                override = default;

    QString name()                 const override;
    QString iid()                  const override;
    QIcon   icon()                 const override;
    QString details()              const override;
    QString description()          const override;
    QList<DPluginAuthor> authors() const override;
    QString handbookSection()      const override;
    QString handbookChapter()      const override;
    QString handbookReference()    const override;

    /// Create the batch tool instances handled by the plugin.
    void setup(QObject* const)           override;
};

} // namespace DigikamBqmChannelMixerPlugin
