/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2005-24-01
 * Description : Channels mixer filter
 *
 * SPDX-FileCopyrightText: 2005-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2010      by Martin Klapetek <martin dot klapetek at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Local includes

#include "digikam_export.h"
#include "dimgthreadedfilter.h"
#include "digikam_globals.h"

namespace Digikam
{

class DImg;

/**
 * @class MixerContainer
 * @brief A container of Channel Mixer filter settings.
 *
 * This structure holds the per-output-channel Red/Green/Blue gain values
 * used by MixerFilter, the Monochrome mode flag, and the Preserve Luminosity
 * option. In Monochrome mode, the black* gain members are used to compute
 * the gray output level.
 */
class DIGIKAM_EXPORT MixerContainer
{

public:

    MixerContainer()  = default;
    ~MixerContainer() = default;

public:

    bool   bPreserveLum     = true;   ///< Preserve the image luminosity when mixing channels.
    bool   bMonochrome      = false;  ///< Use Monochrome mode to convert to Black and White.

    // Standard settings.

    double redRedGain       = 1.0;    ///< Red gain applied to the Red output channel.
    double redGreenGain     = 0.0;    ///< Green gain applied to the Red output channel.
    double redBlueGain      = 0.0;    ///< Blue gain applied to the Red output channel.
    double greenRedGain     = 0.0;    ///< Red gain applied to the Green output channel.
    double greenGreenGain   = 1.0;    ///< Green gain applied to the Green output channel.
    double greenBlueGain    = 0.0;    ///< Blue gain applied to the Green output channel.
    double blueRedGain      = 0.0;    ///< Red gain applied to the Blue output channel.
    double blueGreenGain    = 0.0;    ///< Green gain applied to the Blue output channel.
    double blueBlueGain     = 1.0;    ///< Blue gain applied to the Blue output channel.

    // Monochrome settings.

    double blackRedGain     = 1.0;    ///< Red gain used for the gray output level.
    double blackGreenGain   = 0.0;    ///< Green gain used for the gray output level.
    double blackBlueGain    = 0.0;    ///< Blue gain used for the gray output level.
};

// -----------------------------------------------------------------------------------------------

/**
 * @class MixerFilter
 * @brief A DImg threaded filter to mix color channels.
 *
 * This filter mixes the Red/Green/Blue color channels of an image using
 * the per-channel gains defined in a MixerContainer instance. It supports
 * a Monochrome mode to convert the image to Black and White, and an option
 * to preserve the image luminosity while mixing.
 */
class DIGIKAM_EXPORT MixerFilter : public DImgThreadedFilter
{
    Q_OBJECT

public:

    /// Standard constructor. No-op filter instance.
    explicit MixerFilter(QObject* const parent = nullptr);

    /**
     * Standard constructor: mix the image channels with the given settings.
     *
     * @param orgImage The source image data to filter.
     * @param parent   The parent object.
     * @param settings The mixer settings container to apply.
     */
    explicit MixerFilter(DImg* const orgImage,
                         QObject* const parent = nullptr,
                         const MixerContainer& settings = MixerContainer());
    ~MixerFilter()                                         override;

    /// Return the static filter identifier string.
    static QString FilterIdentifier()
    {
        return QLatin1String("digikam:MixerFilter");
    }

    /// Return the static i18n displayable name of the filter.
    static QString DisplayableName();

    /// Return the static list of supported filter versions.
    static QList<int> SupportedVersions()
    {
        return QList<int>() << 1;
    }

    /// Return the static current filter version.
    static int CurrentVersion()
    {
        return 1;
    }

    QString filterIdentifier()                       const override
    {
        return FilterIdentifier();
    }

    /**
     * Return the filter action describing the current mixer settings,
     * to record in image history metadata.
     */
    FilterAction filterAction()                            override;

    /**
     * Read the mixer settings from a filter action,
     * as recorded in image history metadata.
     *
     * @param action The filter action to read parameters from.
     */
    void readParameters(const FilterAction& action)        override;

private:

    /// Filter the image data and apply the channel mixing.
    void filterImage()                                     override;

    /**
     * Compute the normalization factor applied to the output channel
     * when the luminosity is preserved.
     */
    inline double CalculateNorm(double RedGain, double GreenGain, double BlueGain, bool bPreserveLum);

    /**
     * Mix the R, G, B pixel components with the given channel gains,
     * and return the resulting clamped component value.
     */
    inline unsigned short MixPixel(double RedGain, double GreenGain, double BlueGain,
                                   unsigned short R, unsigned short G, unsigned short B, bool sixteenBit,
                                   double Norm);

private:

    MixerContainer m_settings;
};

} // namespace Digikam
