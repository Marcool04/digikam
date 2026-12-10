/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-01
 * Description : unit tests for IccSettings monitor profile resolution.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "iccsettings_utest.h"

// Qt includes

#include <QImage>
#include <QTemporaryFile>
#include <QWidget>

// Local includes

#include "dimg.h"
#include "iccmanager.h"
#include "iccprofile.h"
#include "iccsettings.h"
#include "iccsettingscontainer.h"
#include "icctransform.h"

using namespace Digikam;

QTEST_MAIN(IccSettingsTest)

void IccSettingsTest::testMonitorProfileFallbackAndCaching()
{
    IccSettings* const settings = IccSettings::instance();
    QVERIFY(settings != nullptr);

    IccProfile first  = settings->monitorProfile(nullptr);
    IccProfile second = settings->monitorProfile(nullptr);

    QVERIFY(!first.isNull());
    QVERIFY(first == second);
}

void IccSettingsTest::testMonitorProfileFromSystemSafeWithNullWidget()
{
    IccSettings* const settings = IccSettings::instance();
    QVERIFY(settings != nullptr);

    // Must not crash when called with unshown widgets or without a display compositor.

    QWidget unshownWidget;
    IccProfile profile = settings->monitorProfile(&unshownWidget);
    QVERIFY(!profile.isNull());

    const bool fromSystemFirst  = settings->monitorProfileFromSystem();
    const bool fromSystemSecond = settings->monitorProfileFromSystem();
    QCOMPARE(fromSystemFirst, fromSystemSecond);
}

void IccSettingsTest::testCompositorColorManagedDefaultAndSafe()
{
    IccSettings* const settings = IccSettings::instance();
    QVERIFY(settings != nullptr);

    // Under non-Wayland platforms (e.g. offscreen QPA in CI), compositor management is false.

    QVERIFY(!settings->isCompositorColorManaged());
    QCOMPARE(settings->isCompositorColorManaged(), false);

    IccProfile display = IccManager::displayProfile(nullptr);
    QVERIFY(!display.isNull());
}

void IccSettingsTest::testDisplayTransformSRGBContract()
{
    IccProfile srgb = IccProfile::sRGB();
    QVERIFY(srgb.open());

    IccProfile adobe = IccProfile::adobeRGB();
    QVERIFY(adobe.open());

    QTemporaryFile workspaceFile;
    QString workspacePath = srgb.filePath();

    if (workspacePath.isEmpty())
    {
        QVERIFY(workspaceFile.open());
        workspaceFile.write(srgb.data());
        workspaceFile.flush();
        workspacePath = workspaceFile.fileName();
    }

    ICCSettingsContainer settings;
    settings.enableCM         = true;
    settings.workspaceProfile = workspacePath;

    // sRGB content toward an sRGB-assumed compositor surface skips LittleCMS transform.

    DImg srgbImage(8, 8, false, false);
    srgbImage.setIccProfile(srgb);
    IccManager srgbManager(srgbImage, settings);
    IccTransform srgbTrans = srgbManager.displayTransform(IccProfile::sRGB());
    QVERIFY(!srgbTrans.willHaveEffect());

    // Wide-gamut content toward an sRGB-assumed surface still converts into sRGB.

    DImg adobeImage(8, 8, false, false);
    adobeImage.setIccProfile(adobe);
    IccManager adobeManager(adobeImage, settings);
    IccTransform adobeTrans = adobeManager.displayTransform(IccProfile::sRGB());
    QVERIFY(adobeTrans.willHaveEffect());

    IccProfile output = adobeTrans.outputProfile();
    QVERIFY(output.isSameProfileAs(srgb));

    // QImage display helper assumes sRGB input; targeting sRGB must remain a no-op.

    QImage qimg(8, 8, QImage::Format_ARGB32);
    qimg.fill(Qt::red);
    const QImage original = qimg;
    IccManager::transformForDisplay(qimg, IccProfile::sRGB());
    QCOMPARE(qimg, original);
}

void IccSettingsTest::testCompositorGamma22TargetContract()
{
    IccSettings* const iccSettings = IccSettings::instance();
    QVERIFY(iccSettings != nullptr);

    struct CompositorManagedResetGuard
    {
        IccSettings* settings = nullptr;

        ~CompositorManagedResetGuard()
        {
            if (settings)
            {
                settings->resetCompositorColorManagedForTest();
            }
        }
    } guard{iccSettings};

    IccProfile srgb    = IccProfile::sRGB();
    IccProfile gamma22 = IccProfile::sRGBGamma22();
    IccProfile adobe   = IccProfile::adobeRGB();

    QVERIFY(srgb.open());
    QVERIFY(!gamma22.isNull());
    QVERIFY(gamma22.open());
    QVERIFY(adobe.open());

    IccProfile compositorTarget = IccSettings::compositorTargetProfile();

    QCOMPARE(gamma22.type(), IccProfile::Display);
    QCOMPARE(gamma22.description(), QStringLiteral("sRGB (Pure Gamma 2.2)"));
    QVERIFY(!gamma22.isSameProfileAs(srgb));
    QVERIFY(gamma22.isSameProfileAs(compositorTarget));

    QTemporaryFile workspaceFile;
    QString workspacePath = srgb.filePath();

    if (workspacePath.isEmpty())
    {
        QVERIFY(workspaceFile.open());
        workspaceFile.write(srgb.data());
        workspaceFile.flush();
        workspacePath = workspaceFile.fileName();
    }

    ICCSettingsContainer cmSettings;
    cmSettings.enableCM         = true;
    cmSettings.workspaceProfile = workspacePath;

    auto makeGrayAdobeImage = [&adobe]()
    {
        DImg img(8, 8, false, false);
        uchar* const pixels = img.bits();

        for (uint i = 0 ; i < img.numPixels() ; ++i)
        {
            pixels[i * 4 + 0] = 16;
            pixels[i * 4 + 1] = 16;
            pixels[i * 4 + 2] = 16;
            pixels[i * 4 + 3] = 255;
        }

        img.setIccProfile(adobe);

        return img;
    };

    // 1. Non-compositor-managed mode: wide-gamut input must target piecewise srgb-d65.

    iccSettings->setCompositorColorManagedForTest(false);
    QVERIFY(!iccSettings->isCompositorColorManaged());

    DImg nonManagedImage = makeGrayAdobeImage();
    IccManager nonManagedManager(nonManagedImage, cmSettings);
    IccTransform nonManagedTrans = nonManagedManager.displayTransform(IccProfile::sRGB());

    QVERIFY(nonManagedTrans.willHaveEffect());
    IccProfile nonManagedOutput = nonManagedTrans.outputProfile();
    QVERIFY(nonManagedOutput.isSameProfileAs(srgb));
    QVERIFY(!nonManagedOutput.isSameProfileAs(gamma22));

    nonManagedManager.transformForDisplay(IccProfile::sRGB());
    const DImg nonManagedResult = nonManagedManager.image();
    QVERIFY(nonManagedResult.getIccProfile().isSameProfileAs(srgb));

    // 2. Compositor-managed mode: wide-gamut input must target pure gamma 2.2.

    iccSettings->setCompositorColorManagedForTest(true);
    QVERIFY(iccSettings->isCompositorColorManaged());
    QVERIFY(iccSettings->monitorProfileFromSystem());
    QVERIFY(iccSettings->monitorProfile(nullptr).isSameProfileAs(gamma22));

    DImg managedImage = makeGrayAdobeImage();
    IccManager managedManager(managedImage, cmSettings);
    IccTransform managedTrans = managedManager.displayTransform(IccProfile::sRGB());

    QVERIFY(managedTrans.willHaveEffect());
    IccProfile managedOutput = managedTrans.outputProfile();
    QVERIFY(managedOutput.isSameProfileAs(gamma22));
    QVERIFY(!managedOutput.isSameProfileAs(srgb));

    managedManager.transformForDisplay(IccProfile::sRGB());
    const DImg managedResult = managedManager.image();
    QVERIFY(managedResult.getIccProfile().isSameProfileAs(gamma22));

    // Verify shadow curve actually differs from piecewise srgb-d65 on dark AdobeRGB grays.

    QVERIFY(managedResult.bits()[0] != nonManagedResult.bits()[0]);

    // Standard sRGB content remains bypassed under compositor-managed mode.

    DImg srgbImage(8, 8, false, false);
    srgbImage.setIccProfile(srgb);
    IccManager srgbManager(srgbImage, cmSettings);
    IccTransform srgbTrans = srgbManager.displayTransform(gamma22);
    QVERIFY(!srgbTrans.willHaveEffect());

    // QImage helper short-circuits under compositor-managed mode even with a wide profile.

    QImage qimg(8, 8, QImage::Format_ARGB32);
    qimg.fill(Qt::red);
    const QImage original = qimg;
    IccManager::transformForDisplay(qimg, adobe);
    QCOMPARE(qimg, original);
}
