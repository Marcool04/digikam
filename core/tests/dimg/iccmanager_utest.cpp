/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-22
 * Description : an unit-test for IccManager::getTransform profile assignment
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "iccmanager_utest.h"

// Qt includes

#include <QTemporaryFile>

// Local includes

#include "iccprofile.h"
#include "icctransform.h"

QTEST_MAIN(IccManagerTest)

namespace
{

IccProfile fakeProfile(const char* const tag)
{
    return IccProfile(QByteArray(tag));
}

DImg imageWithProfile(const IccProfile& profile)
{
    DImg img(16, 16, false, false);
    img.setIccProfile(profile);

    return img;
}

} // namespace

void IccManagerTest::testRetagCarriesAssignedProfile()
{
    const IccProfile embedded = fakeProfile("embedded-profile-data");
    const IccProfile specified = fakeProfile("specified-profile-data");

    ICCSettingsContainer settings;
    TestIccManager manager(imageWithProfile(embedded), settings);

    QVERIFY(manager.image().getIccProfile() == embedded);

    // Re-tag only: assign the specified profile without converting pixels.

    IccTransform trans;
    manager.getTransform(trans, ICCSettingsContainer::UseSpecifiedProfile | ICCSettingsContainer::KeepProfile, specified);

    // No pixel conversion for a pure assignment.

    QVERIFY(!trans.willHaveEffect());

    // The assigned profile must be carried as the transform output, so that
    // post-loading consumers tag the image and mark it modified.

    QVERIFY(!trans.outputProfile().isNull());
    QVERIFY(trans.outputProfile() == specified);
    QVERIFY(trans.inputProfile() == specified);

    // The manager's image is tagged with the assigned profile.

    QVERIFY(manager.image().getIccProfile() == specified);
}

void IccManagerTest::testLeaveFileUntaggedSkipsAssignment()
{
    const IccProfile embedded  = fakeProfile("embedded-profile-data");
    const IccProfile specified = fakeProfile("specified-profile-data");

    ICCSettingsContainer settings;
    TestIccManager manager(imageWithProfile(embedded), settings);

    IccTransform trans;
    manager.getTransform(trans, ICCSettingsContainer::UseSpecifiedProfile |
                                ICCSettingsContainer::KeepProfile         |
                                ICCSettingsContainer::LeaveFileUntagged,
                         specified);

    QVERIFY(!trans.willHaveEffect());
    QVERIFY(trans.outputProfile().isNull());
    QVERIFY(manager.image().getIccProfile() == embedded);
}

void IccManagerTest::testSameInputProfileSkipsAssignment()
{
    const IccProfile embedded = fakeProfile("embedded-profile-data");

    ICCSettingsContainer settings;
    TestIccManager manager(imageWithProfile(embedded), settings);

    // Interpreting with the already embedded profile is a no-op.

    IccTransform trans;
    manager.getTransform(trans, ICCSettingsContainer::UseEmbeddedProfile | ICCSettingsContainer::KeepProfile, IccProfile());

    QVERIFY(!trans.willHaveEffect());
    QVERIFY(trans.outputProfile().isNull());
    QVERIFY(manager.image().getIccProfile() == embedded);
}

void IccManagerTest::testConvertToWorkspaceSetsOutputProfile()
{
    const IccProfile embedded   = fakeProfile("embedded-profile-data");
    const IccProfile specified  = fakeProfile("specified-profile-data");

    // A workspace profile is addressed by path; use a scratch file.

    QTemporaryFile workspaceFile;
    QVERIFY2(workspaceFile.open(), "Cannot create the workspace profile fixture");
    workspaceFile.write("workspace-profile-data");
    workspaceFile.flush();

    const QString workspacePath = workspaceFile.fileName();

    ICCSettingsContainer settings;
    settings.workspaceProfile   = workspacePath;

    TestIccManager manager(imageWithProfile(embedded), settings);

    IccTransform trans;
    manager.getTransform(trans, ICCSettingsContainer::UseSpecifiedProfile | ICCSettingsContainer::ConvertToWorkspace, specified);

    // A real conversion: input is the specified profile, output the workspace.

    QVERIFY(trans.willHaveEffect());
    QVERIFY(trans.inputProfile() == specified);
    QVERIFY(trans.outputProfile() == IccProfile(workspacePath));
}
