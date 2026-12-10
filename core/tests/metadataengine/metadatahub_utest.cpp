/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : unit-test to check MetadataHub rating write behavior
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "metadatahub_utest.h"

// Qt includes

#include <QDateTime>
#include <QScopedPointer>
#include <QTest>

// Local includes

#include "digikam_debug.h"
#include "digikam_globals.h"
#include "dmetadata.h"
#include "metaengine.h"
#include "metaenginesettingscontainer.h"
#include "metadatahub.h"
#include "template.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(MetadataHubTest)

class TestHub : public MetadataHub
{
public:

    void loadRating(int rating)
    {
        load(QDateTime(), CaptionsMap(), CaptionsMap(), NoColorLabel, NoPickLabel, rating, Template());
    }

    bool writeRating(DMetadata& metadata, const MetaEngineSettingsContainer& settings)
    {
        return write(metadata, WRITE_RATING, settings);
    }
};

MetadataHubTest::MetadataHubTest(QObject* const parent)
    : QObject(parent)
{
}

void MetadataHubTest::initTestCase()
{
    MetaEngine::initializeExiv2();
    qCDebug(DIGIKAM_TESTS_LOG) << "Using Exiv2 Version:" << MetaEngine::Exiv2Version();
}

void MetadataHubTest::testNoRatingIsNotWritten()
{
    MetaEngineSettingsContainer settings;
    settings.saveRating = true;

    TestHub hub;
    hub.loadRating(NoRating);

    QVERIFY(!hub.willWriteMetadata(MetadataHub::WRITE_RATING, settings));

    QScopedPointer<DMetadata> metadata(new DMetadata);

    // Trick dmetadata, so it will think that we have a file path

    metadata->setFilePath(QLatin1String("random.org"));

    hub.writeRating(*metadata, settings);
    QCOMPARE(metadata->getItemRating(), -1);
}

void MetadataHubTest::testRatingIsWritten()
{
    MetaEngineSettingsContainer settings;
    settings.saveRating = true;

    TestHub hub;
    hub.loadRating(3);

    QVERIFY(hub.willWriteMetadata(MetadataHub::WRITE_RATING, settings));

    QScopedPointer<DMetadata> metadata(new DMetadata);

    metadata->setFilePath(QLatin1String("random.org"));

    QVERIFY(hub.writeRating(*metadata, settings));
    QCOMPARE(metadata->getItemRating(), 3);
}

#include "moc_metadatahub_utest.cpp"
