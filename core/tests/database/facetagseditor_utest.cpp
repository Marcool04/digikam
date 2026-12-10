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

#include "facetagseditor_utest.h"

// Qt includes

#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QUrl>

// Local includes

#include "collectionmanager.h"
#include "collectionscanner.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "coredbbackend.h"
#include "coredbconstants.h"
#include "dbengineparameters.h"
#include "dpluginloader.h"
#include "facetags.h"
#include "facetagseditor.h"
#include "metaengine.h"
#include "tagregion.h"
#include "tagscache.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(FaceTagsEditorTest)

namespace
{

const QString zeroRegion  = QLatin1String("<rect x=\"0\" y=\"0\" width=\"0\" height=\"0\"/>");
const QString validRegion = QLatin1String("<rect x=\"1\" y=\"2\" width=\"3\" height=\"4\"/>");

QByteArray app1Segment(const QByteArray& payload)
{
    const int length = payload.size() + 2;
    QByteArray segment("\xFF\xE1");

    return segment.append(char(length >> 8)).append(char(length & 0xFF)).append(payload);
}

/// A face in the metadata of an image: rectangle and name.
using MetadataFace = QPair<QString, QString>;

/**
 * A JPEG with face regions in its metadata. If it is not readable, it has
 * the metadata but no image data, so its size is unknown.
 */
QByteArray jpegWithFaces(bool readable, const QList<MetadataFace>& faces,
                         const QString& tagPath = QString(), int orientation = 1)
{
    QString regions;

    for (const MetadataFace& face : faces)
    {
        regions += QString::fromLatin1("<rdf:li MPReg:Rectangle=\"%1\" MPReg:PersonDisplayName=\"%2\"/>")
                   .arg(face.first, face.second);
    }

    const QString xmp = QString::fromLatin1(
        "<x:xmpmeta xmlns:x=\"adobe:ns:meta/\">"
        "<rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
        "<rdf:Description rdf:about=\"\" "
        "xmlns:digiKam=\"http://www.digikam.org/ns/1.0/\" "
        "xmlns:MP=\"http://ns.microsoft.com/photo/1.2/\" "
        "xmlns:MPRI=\"http://ns.microsoft.com/photo/1.2/t/RegionInfo#\" "
        "xmlns:MPReg=\"http://ns.microsoft.com/photo/1.2/t/Region#\">"
        "<digiKam:TagsList><rdf:Seq>%1</rdf:Seq></digiKam:TagsList>"
        "<MP:RegionInfo rdf:parseType=\"Resource\"><MPRI:Regions><rdf:Bag>%2"
        "</rdf:Bag></MPRI:Regions></MP:RegionInfo>"
        "</rdf:Description></rdf:RDF></x:xmpmeta>")
        .arg(tagPath.isEmpty() ? QString() : QLatin1String("<rdf:li>") + tagPath + QLatin1String("</rdf:li>"),
             regions);

    // A minimal EXIF block holding only the orientation.

    QByteArray exif = QByteArray::fromHex("457869660000"                // "Exif"
                                          "4d4d002a00000008"            // TIFF header
                                          "000101120003000000010000"    // one entry: orientation
                                          "000000000000");
    exif[25]        = char(orientation);

    QByteArray jpeg("\xFF\xD8\xFF\xD9");     // Start and end of image only.

    if (readable)
    {
        QImage image(8, 8, QImage::Format_RGB32);
        image.fill(Qt::white);
        jpeg.clear();
        QBuffer buffer(&jpeg);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "JPEG");
    }

    return jpeg.insert(2, app1Segment(exif) +
                          app1Segment(QByteArray("http://ns.adobe.com/xap/1.0/") + '\0' + xmp.toUtf8()));
}

const QString middle      = QLatin1String("0.25, 0.25, 0.5, 0.5");
const QString middleSaved = QLatin1String("<rect x=\"2\" y=\"2\" width=\"4\" height=\"4\"/>");

} // namespace

void FaceTagsEditorTest::initTestCase()
{
    QVERIFY(m_dir.isValid());
    MetaEngine::initializeExiv2();

    // The image loader plugins are needed to get the image size when scanning.

    qputenv("DK_PLUGIN_PATH", QDir(qApp->applicationDirPath()).canonicalPath().toUtf8());
    DPluginLoader::instance()->init();
    QVERIFY(!DPluginLoader::instance()->allPlugins().isEmpty());

    const QString collection = m_dir.filePath(QLatin1String("collection"));
    QVERIFY(QDir().mkpath(collection));

    QImage image(8, 8, QImage::Format_RGB32);
    image.fill(Qt::white);
    QVERIFY(image.save(collection + QLatin1String("/image.png")));

    const QString dbFile = m_dir.filePath(QLatin1String("digikam4.db"));
    DbEngineParameters params(QLatin1String("QSQLITE"),
                              dbFile,
                              QLatin1String("QSQLITE"),
                              dbFile);
    CoreDbAccess::setParameters(params, CoreDbAccess::MainApplication);
    QVERIFY(CoreDbAccess::checkReadyForUse(nullptr));

    CollectionManager::instance()->addLocation(QUrl::fromLocalFile(collection));
    CollectionScanner().completeScan();

    QList<QVariant> ids;
    CoreDbAccess().backend()->execSql(QLatin1String("SELECT id FROM Images;"), &ids);
    QCOMPARE(ids.size(), 1);
    m_imageId = ids.first().toLongLong();
}

void FaceTagsEditorTest::cleanup()
{
    CoreDbAccess().backend()->execSql(QLatin1String("DELETE FROM ImageTagProperties;"));
}

void FaceTagsEditorTest::addRow(int tagId, const QString& property, const QString& value) const
{
    CoreDbAccess().db()->addImageTagProperty(m_imageId, tagId, property, value);
}

QStringList FaceTagsEditorTest::rows() const
{
    QList<QVariant> values;
    CoreDbAccess().backend()->execSql(QLatin1String("SELECT property, value FROM ImageTagProperties "
                                                    "WHERE imageid=? ORDER BY property, value;"),
                                      m_imageId, &values);
    QStringList result;

    for (int i = 0 ; i < values.size() ; i += 2)
    {
        result << values.at(i).toString() + QLatin1Char(' ') + values.at(i + 1).toString();
    }

    return result;
}

FaceTagsIface FaceTagsEditorTest::viewFace(int tagId, const QString& property) const
{
    QList<QVariant> values;
    CoreDbAccess().backend()->execSql(QLatin1String("SELECT value FROM ImageTagProperties "
                                                    "WHERE imageid=? AND tagid=? AND property=?;"),
                                      m_imageId, tagId, property, &values);

    if (values.isEmpty())
    {
        return FaceTagsIface();
    }

    const QList<QVariant> listing = { values.first(), property, tagId };

    return FaceTagsIface::fromVariant(FaceTagsIface::fromListing(m_imageId, listing).toVariant());
}

void FaceTagsEditorTest::scan(const QString& name, const QByteArray& jpeg)
{
    // A non-ASCII file name.

    const QString fileName = name + QString::fromUtf8(" é.jpg");
    QFile file(m_dir.filePath(QLatin1String("collection/") + fileName));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(jpeg);
    file.close();

    CollectionScanner().scanFile(file.fileName(), CollectionScanner::Rescan);

    QList<QVariant> ids;
    CoreDbAccess().backend()->execSql(QLatin1String("SELECT id FROM Images WHERE name=?;"), fileName, &ids);
    QCOMPARE(ids.size(), 1);
    m_imageId = ids.first().toLongLong();
}

QStringList FaceTagsEditorTest::persons() const
{
    QStringList result;
    const QList<int> tagIds = CoreDbAccess().db()->getItemTagIDs(m_imageId);

    for (int tagId : tagIds)
    {
        if (FaceTags::isPerson(tagId))
        {
            result << TagsCache::instance()->tagPath(tagId, TagsCache::NoLeadingSlash);
        }
    }

    result.sort();

    return result;
}

void FaceTagsEditorTest::testRemoveInvalidRegion_data()
{
    QTest::addColumn<QString>("value");

    QTest::newRow("zero size")      << zeroRegion;
    QTest::newRow("zero size, off origin")
        << QString::fromLatin1("<rect x=\"0\" y=\"1600\" width=\"0\" height=\"0\"/>");
    QTest::newRow("zero width")
        << QString::fromLatin1("<rect x=\"10\" y=\"10\" width=\"0\" height=\"20\"/>");
    QTest::newRow("integer limits")
        << QString::fromLatin1("<rect x=\"-2147483648\" y=\"-2147483648\" "
                               "width=\"-2147483648\" height=\"-2147483648\"/>");
    QTest::newRow("not xml")        << QString::fromUtf8("pas un visage é");
    QTest::newRow("very long")      << QString(100000, QLatin1Char('x'));
    QTest::newRow("empty")          << QString::fromLatin1("");
    QTest::newRow("null")           << QString();
}

void FaceTagsEditorTest::testRemoveInvalidRegion()
{
    QFETCH(QString, value);

    const int unknown      = FaceTags::unknownPersonTagId();
    const QString property = ImageTagPropertyName::autodetectedFace();

    addRow(unknown, property, value);

    const FaceTagsIface face = viewFace(unknown, property);
    QVERIFY(!face.isNull());
    QVERIFY(!face.region().isValid());

    FaceTagsEditor().removeFace(face);

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testRemoveInvalidRegionKeepsOtherFaces()
{
    const int unknown      = FaceTags::unknownPersonTagId();
    const QString property = ImageTagPropertyName::autodetectedFace();

    addRow(unknown, property, zeroRegion);
    const FaceTagsIface face = viewFace(unknown, property);
    addRow(unknown, property, validRegion);

    FaceTagsEditor().removeFace(face);

    QCOMPARE(rows(), QStringList() << property + QLatin1Char(' ') + validRegion);
}

void FaceTagsEditorTest::testRemoveInvalidSuggestedFace()
{
    // A face with a suggested name has a second entry on the Unconfirmed tag.

    const int person       = FaceTags::getOrCreateTagForPerson(QLatin1String("Suggested"));
    const QString property = ImageTagPropertyName::autodetectedFace();
    const QString region   = QLatin1String("<rect x=\"10\" y=\"10\" width=\"0\" height=\"20\"/>");

    addRow(person, property, region);
    addRow(FaceTags::unconfirmedPersonTagId(), ImageTagPropertyName::autodetectedPerson(),
           QString::fromLatin1("%1,%2,%3").arg(person).arg(property, region));

    FaceTagsEditor().removeFace(viewFace(person, property));

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testIgnoreInvalidRegion()
{
    const int unknown = FaceTags::unknownPersonTagId();
    const int ignored = FaceTags::ignoredPersonTagId();

    addRow(unknown, ImageTagPropertyName::autodetectedFace(), zeroRegion);

    FaceTagsEditor().changeTag(viewFace(unknown, ImageTagPropertyName::autodetectedFace()), ignored);

    // The face has moved, it is not duplicated, and it keeps its text.

    QCOMPARE(rows(), QStringList() << ImageTagPropertyName::ignoredFace() + QLatin1Char(' ') + zeroRegion);

    FaceTagsEditor().removeFace(viewFace(ignored, ImageTagPropertyName::ignoredFace()));

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testNameInvalidRegion()
{
    const int unknown = FaceTags::unknownPersonTagId();
    const int person  = FaceTags::getOrCreateTagForPerson(QString::fromUtf8("Zoë"));

    addRow(unknown, ImageTagPropertyName::autodetectedFace(), zeroRegion);

    FaceTagsEditor().confirmName(viewFace(unknown, ImageTagPropertyName::autodetectedFace()), person);

    QCOMPARE(rows(), QStringList({ ImageTagPropertyName::faceToTrain() + QLatin1Char(' ') + zeroRegion,
                                   ImageTagPropertyName::tagRegion()   + QLatin1Char(' ') + zeroRegion }));

    FaceTagsEditor().removeFace(viewFace(person, ImageTagPropertyName::tagRegion()));

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testNameInvalidSuggestedFace()
{
    // Naming it differently saves the suggestion as rejected.

    const int suggested = FaceTags::getOrCreateTagForPerson(QLatin1String("Wrong"));
    const int person    = FaceTags::getOrCreateTagForPerson(QLatin1String("Right"));

    addRow(suggested, ImageTagPropertyName::autodetectedFace(), zeroRegion);

    FaceTagsEditor().confirmName(viewFace(suggested, ImageTagPropertyName::autodetectedFace()), person);

    QVERIFY(rows().contains(ImageTagPropertyName::faceTagExtendedData() + QLatin1Char(' ') +
                            zeroRegion + QLatin1Char(',') + QString::number(suggested)));

    FaceTagsEditor().removeFace(viewFace(person, ImageTagPropertyName::tagRegion()));

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testRemoveRejectedListOfInvalidRegion()
{
    const int person    = FaceTags::getOrCreateTagForPerson(QLatin1String("Rejected"));
    const QString extra = ImageTagPropertyName::faceTagExtendedData();

    addRow(person, ImageTagPropertyName::tagRegion(), zeroRegion);
    const FaceTagsIface face = viewFace(person, ImageTagPropertyName::tagRegion());
    addRow(person, extra, zeroRegion  + QLatin1String(",5"));
    addRow(person, extra, validRegion + QLatin1String(",7"));

    FaceTagsEditor().removeRejectedFaceTagList(face);

    QCOMPARE(rows(), QStringList({ extra + QLatin1Char(' ') + validRegion + QLatin1String(",7"),
                                   ImageTagPropertyName::tagRegion() + QLatin1Char(' ') + zeroRegion }));
}

void FaceTagsEditorTest::testRemoveLeftoverEntries()
{
    // The state from bug 527716, after trying to ignore and to name the face.

    const int unknown = FaceTags::unknownPersonTagId();
    const int ignored = FaceTags::ignoredPersonTagId();
    const int person  = FaceTags::getOrCreateTagForPerson(QLatin1String("Dummy"));

    addRow(unknown, ImageTagPropertyName::autodetectedFace(), zeroRegion);
    addRow(ignored, ImageTagPropertyName::ignoredFace(),      QString());
    addRow(person,  ImageTagPropertyName::tagRegion(),        QString());
    addRow(person,  ImageTagPropertyName::faceToTrain(),      QString());

    FaceTagsEditor().removeFace(viewFace(unknown, ImageTagPropertyName::autodetectedFace()));
    FaceTagsEditor().removeFace(viewFace(ignored, ImageTagPropertyName::ignoredFace()));
    FaceTagsEditor().removeFace(viewFace(person,  ImageTagPropertyName::tagRegion()));

    QCOMPARE(rows(), QStringList());
}

void FaceTagsEditorTest::testRemoveEmptyEntryKeepsOtherFaces_data()
{
    QTest::addColumn<int>("tagId");
    QTest::addColumn<QString>("property");
    QTest::addColumn<QString>("empty");

    const int unknown = FaceTags::unknownPersonTagId();
    const int ignored = FaceTags::ignoredPersonTagId();

    QTest::newRow("ignored, null")  << ignored << QString(ImageTagPropertyName::ignoredFace())      << QString();
    QTest::newRow("ignored, empty") << ignored << QString(ImageTagPropertyName::ignoredFace())      << QString::fromLatin1("");
    QTest::newRow("unknown, null")  << unknown << QString(ImageTagPropertyName::autodetectedFace()) << QString();
    QTest::newRow("unknown, empty") << unknown << QString(ImageTagPropertyName::autodetectedFace()) << QString::fromLatin1("");
}

void FaceTagsEditorTest::testRemoveEmptyEntryKeepsOtherFaces()
{
    QFETCH(int,     tagId);
    QFETCH(QString, property);
    QFETCH(QString, empty);

    addRow(tagId, property, empty);
    const FaceTagsIface face = viewFace(tagId, property);
    addRow(tagId, property, validRegion);
    addRow(tagId, property, middleSaved);

    FaceTagsEditor().removeFace(face);

    QCOMPARE(rows(), QStringList({ property + QLatin1Char(' ') + validRegion,
                                   property + QLatin1Char(' ') + middleSaved }));
}

void FaceTagsEditorTest::testRemoveEmptyEntryKeepsNamedFace_data()
{
    QTest::addColumn<QString>("empty");

    QTest::newRow("null")  << QString();
    QTest::newRow("empty") << QString::fromLatin1("");
}

void FaceTagsEditorTest::testRemoveEmptyEntryKeepsNamedFace()
{
    QFETCH(QString, empty);

    const int person       = FaceTags::getOrCreateTagForPerson(QString::fromUtf8("Zoë Named"));
    const QString region   = ImageTagPropertyName::tagRegion();
    const QString training = ImageTagPropertyName::faceToTrain();
    const QString extra    = ImageTagPropertyName::faceTagExtendedData();

    addRow(person, region,   empty);
    addRow(person, training, empty);
    addRow(person, extra,    QLatin1String(",7"));
    const FaceTagsIface face = viewFace(person, region);

    FaceTagsEditor().add(m_imageId, person, TagRegion(QRect(1, 2, 3, 4)), true);
    addRow(person, extra, validRegion + QLatin1String(",5"));

    FaceTagsEditor().removeFace(face);

    QCOMPARE(rows(), QStringList({ extra    + QLatin1Char(' ') + validRegion + QLatin1String(",5"),
                                   training + QLatin1Char(' ') + validRegion,
                                   region   + QLatin1Char(' ') + validRegion }));
    QCOMPARE(persons(), QStringList(QString::fromUtf8("People/Zoë Named")));
}

void FaceTagsEditorTest::testUnignoreEmptyEntryKeepsOtherFaces()
{
    const int ignored      = FaceTags::ignoredPersonTagId();
    const QString property = ImageTagPropertyName::ignoredFace();

    addRow(ignored, property, QString());
    const FaceTagsIface face = viewFace(ignored, property);
    addRow(ignored, property, validRegion);

    FaceTagsEditor().changeTag(face, FaceTags::unknownPersonTagId());

    // There is no text to keep, so the moved entry stays empty.

    QCOMPARE(rows(), QStringList({ ImageTagPropertyName::autodetectedFace() + QLatin1Char(' '),
                                   property + QLatin1Char(' ') + validRegion }));
}

void FaceTagsEditorTest::testNameEmptyEntryKeepsOtherFaces()
{
    const int unknown      = FaceTags::unknownPersonTagId();
    const int person       = FaceTags::getOrCreateTagForPerson(QLatin1String("Redrawn"));
    const QString property = ImageTagPropertyName::autodetectedFace();

    addRow(unknown, property, QString());
    const FaceTagsIface face = viewFace(unknown, property);
    addRow(unknown, property, validRegion);

    // Naming it with a region drawn by the user repairs the face.

    FaceTagsEditor().confirmName(face, person, TagRegion(QRect(2, 2, 4, 4)));

    QCOMPARE(rows(), QStringList({ property + QLatin1Char(' ') + validRegion,
                                   ImageTagPropertyName::faceToTrain() + QLatin1Char(' ') + middleSaved,
                                   ImageTagPropertyName::tagRegion()   + QLatin1Char(' ') + middleSaved }));
}

void FaceTagsEditorTest::testRedrawEmptyEntryKeepsOtherFaces()
{
    const int unknown      = FaceTags::unknownPersonTagId();
    const QString property = ImageTagPropertyName::autodetectedFace();

    addRow(unknown, property, QString());
    const FaceTagsIface face = viewFace(unknown, property);
    addRow(unknown, property, validRegion);

    FaceTagsEditor().changeRegion(face, TagRegion(QRect(2, 2, 4, 4)));

    QCOMPARE(rows(), QStringList({ property + QLatin1Char(' ') + validRegion,
                                   property + QLatin1Char(' ') + middleSaved }));
}

void FaceTagsEditorTest::testRemoveRepeatedEmptyEntries()
{
    // Entries without a value cannot be told apart, they are removed together.

    const int ignored      = FaceTags::ignoredPersonTagId();
    const QString property = ImageTagPropertyName::ignoredFace();

    addRow(ignored, property, QString());
    addRow(ignored, property, QString());
    addRow(ignored, property, QString::fromLatin1(""));
    const FaceTagsIface face = viewFace(ignored, property);
    addRow(ignored, property, validRegion);

    FaceTagsEditor().removeFace(face);

    QCOMPARE(rows(), QStringList(property + QLatin1Char(' ') + validRegion));
}

void FaceTagsEditorTest::testScanFaceRegion_data()
{
    QTest::addColumn<bool>("readable");
    QTest::addColumn<QString>("rectangle");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("expectedRow");

    const QString tiny   = QLatin1String("0.0, 0.0, 0.01, 0.01");
    const QString huge   = QLatin1String("0, 0, 1e30, 1e30");
    const QString flat   = QLatin1String("0.25, 0.25, 0.01, 0.5");
    const QString name   = QString::fromUtf8("Zoë");
    const QString pixel  = QLatin1String("0.0, 0.0, 0.125, 0.125");

    QTest::newRow("unreadable image")        << false << middle << QString() << QString();
    QTest::newRow("unreadable image, named") << false << middle << name      << QString();
    QTest::newRow("tiny region")             << true  << tiny   << QString() << QString();
    QTest::newRow("tiny region, named")      << true  << tiny   << name      << QString();
    QTest::newRow("zero width region")       << true  << flat   << QString() << QString();
    QTest::newRow("huge region")             << true  << huge   << QString() << QString();
    QTest::newRow("huge region, named")      << true  << huge   << name      << QString();

    QTest::newRow("one pixel region")        << true  << pixel  << QString()
        << ImageTagPropertyName::autodetectedFace() +
           QLatin1String(" <rect x=\"0\" y=\"0\" width=\"1\" height=\"1\"/>");

    QTest::newRow("normal region")           << true  << middle << QString()
        << ImageTagPropertyName::autodetectedFace() + QLatin1Char(' ') + middleSaved;
    QTest::newRow("normal region, named")    << true  << middle << name
        << ImageTagPropertyName::tagRegion() + QLatin1Char(' ') + middleSaved;
}

void FaceTagsEditorTest::testScanFaceRegion()
{
    QFETCH(bool,    readable);
    QFETCH(QString, rectangle);
    QFETCH(QString, name);
    QFETCH(QString, expectedRow);

    scan(QLatin1String(QTest::currentDataTag()), jpegWithFaces(readable, { { rectangle, name } }));

    QCOMPARE(rows().join(QLatin1Char('\n')), expectedRow);

    // A named face tags the image with that person, with or without a region.
    // An unnamed face without a region adds no person tag.

    QCOMPARE(persons(), name.isEmpty() ? QStringList() : QStringList(QLatin1String("People/") + name));
}

void FaceTagsEditorTest::testScanSeveralFacesWithoutRegion()
{
    scan(QLatin1String("several"), jpegWithFaces(false, { { middle, QLatin1String("Ann") },
                                                          { middle, QLatin1String("Ben") },
                                                          { middle, QString()            } }));

    QCOMPARE(rows(),    QStringList());
    QCOMPARE(persons(), QStringList({ QLatin1String("People/Ann"), QLatin1String("People/Ben") }));
}

void FaceTagsEditorTest::testScanFaceWithTagPath()
{
    scan(QLatin1String("tag path"), jpegWithFaces(false, { { middle, QLatin1String("Gus") } },
                                                  QLatin1String("Family/Gus")));

    QCOMPARE(rows(),    QStringList());
    QCOMPARE(persons(), QStringList(QLatin1String("Family/Gus")));
}

void FaceTagsEditorTest::testRescanKeepsFace_data()
{
    QTest::addColumn<bool>("readable");
    QTest::addColumn<QString>("rectangle");

    QTest::newRow("file became unreadable") << false << middle;
    QTest::newRow("huge region")            << true  << QString::fromLatin1("0, 0, 1e30, 1e30");
}

void FaceTagsEditorTest::testRescanKeepsFace()
{
    QFETCH(bool,    readable);
    QFETCH(QString, rectangle);

    const QString fileName  = QString::fromLatin1("rescan %1").arg(QLatin1String(QTest::currentDataTag()));
    const QString name      = QLatin1String("Hal");
    const QStringList saved = { ImageTagPropertyName::tagRegion() + QLatin1Char(' ') + middleSaved };

    scan(fileName, jpegWithFaces(true, { { middle, name } }));
    QCOMPARE(rows(), saved);

    scan(fileName, jpegWithFaces(readable, { { rectangle, name } }));
    QCOMPARE(rows(), saved);
}

void FaceTagsEditorTest::testRescanRepairedFile()
{
    const QString fileName = QLatin1String("repaired");
    const QString name     = QLatin1String("Ida");

    scan(fileName, jpegWithFaces(false, { { middle, name } }));
    scan(fileName, jpegWithFaces(true,  { { middle, name } }));

    QCOMPARE(rows(), QStringList(ImageTagPropertyName::tagRegion() + QLatin1Char(' ') + middleSaved));
}

void FaceTagsEditorTest::testScanRotatedImage_data()
{
    QTest::addColumn<int>("orientation");
    QTest::addColumn<QString>("expected");

    // The saved rectangle of the region (0, 2, 2x4) in an 8x8 image.

    QTest::newRow("normal")          << 1 << QString::fromLatin1("x=\"0\" y=\"2\" width=\"2\" height=\"4\"");
    QTest::newRow("hflip")           << 2 << QString::fromLatin1("x=\"6\" y=\"2\" width=\"2\" height=\"4\"");
    QTest::newRow("rotate 180")      << 3 << QString::fromLatin1("x=\"6\" y=\"2\" width=\"2\" height=\"4\"");
    QTest::newRow("vflip")           << 4 << QString::fromLatin1("x=\"0\" y=\"2\" width=\"2\" height=\"4\"");
    QTest::newRow("rotate 90 hflip") << 5 << QString::fromLatin1("x=\"2\" y=\"0\" width=\"4\" height=\"2\"");
    QTest::newRow("rotate 90")       << 6 << QString::fromLatin1("x=\"2\" y=\"0\" width=\"4\" height=\"2\"");
    QTest::newRow("rotate 90 vflip") << 7 << QString::fromLatin1("x=\"2\" y=\"6\" width=\"4\" height=\"2\"");
    QTest::newRow("rotate 270")      << 8 << QString::fromLatin1("x=\"2\" y=\"6\" width=\"4\" height=\"2\"");
}

void FaceTagsEditorTest::testScanRotatedImage()
{
    QFETCH(int,     orientation);
    QFETCH(QString, expected);

    const QString fileName = QString::fromLatin1("rotated %1").arg(orientation);

    scan(fileName, jpegWithFaces(true, { { QLatin1String("0.0, 0.25, 0.25, 0.5"), QString() },
                                         { QLatin1String("0.0, 0.0, 0.01, 0.01"), QString() } },
                                 QString(), orientation));

    // Only the first region is saved, the second is smaller than a pixel.

    QCOMPARE(rows(), QStringList(ImageTagPropertyName::autodetectedFace() +
                                 QLatin1String(" <rect ") + expected + QLatin1String("/>")));
}

#include "moc_facetagseditor_utest.cpp"
