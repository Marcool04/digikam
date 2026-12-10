/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-02
 * Description : Unit tests for scanning and removing face regions
 *
 * SPDX-FileCopyrightText: 2026 by Advaith SK
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>
#include <QTemporaryDir>

// Local includes

#include "facetagsiface.h"

class FaceTagsEditorTest : public QObject
{
    Q_OBJECT

public:

    explicit FaceTagsEditorTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanup();

    void testRemoveInvalidRegion_data();
    void testRemoveInvalidRegion();
    void testRemoveInvalidRegionKeepsOtherFaces();
    void testRemoveInvalidSuggestedFace();
    void testIgnoreInvalidRegion();
    void testNameInvalidRegion();
    void testNameInvalidSuggestedFace();
    void testRemoveRejectedListOfInvalidRegion();
    void testRemoveLeftoverEntries();
    void testRemoveEmptyEntryKeepsOtherFaces_data();
    void testRemoveEmptyEntryKeepsOtherFaces();
    void testRemoveEmptyEntryKeepsNamedFace_data();
    void testRemoveEmptyEntryKeepsNamedFace();
    void testUnignoreEmptyEntryKeepsOtherFaces();
    void testNameEmptyEntryKeepsOtherFaces();
    void testRedrawEmptyEntryKeepsOtherFaces();
    void testRemoveRepeatedEmptyEntries();
    void testScanFaceRegion_data();
    void testScanFaceRegion();
    void testScanSeveralFacesWithoutRegion();
    void testScanFaceWithTagPath();
    void testRescanKeepsFace_data();
    void testRescanKeepsFace();
    void testRescanRepairedFile();
    void testScanRotatedImage_data();
    void testScanRotatedImage();

private:

    /// Write the image into the collection, scan it and make it the test image.
    void scan(const QString& name, const QByteArray& jpeg);

    /// The paths of the person tags of the test image.
    QStringList persons() const;

    void addRow(int tagId, const QString& property, const QString& value) const;

    /// The database rows of the test image as "property value" strings.
    QStringList rows() const;

    /// The face of a database row, built the same way as for the People view.
    Digikam::FaceTagsIface viewFace(int tagId, const QString& property) const;

private:

    QTemporaryDir m_dir;
    qlonglong     m_imageId = -1;
};
