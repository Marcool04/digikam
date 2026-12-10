/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-08
 * Description : unit test of the video thumbnail extraction
 *
 * SPDX-FileCopyrightText: 2026 by Mark Cockram
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "videothumbnailer_utest.h"

// Qt includes

#include <QDataStream>
#include <QFile>
#include <QImage>
#include <QFileInfo>
#include <QTemporaryDir>

// Local includes

#include "dtestdatadir.h"
#include "videothumbnailer.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(VideoThumbnailerTest)

namespace
{

/**
 * Path of a clip in the digikam-test-data repository, empty when that
 * repository is not available. The caller skips on an empty path; with the
 * test data present, a missing clip is an error, not a skip.
 * generate.sh next to the synthetic clips reproduces them byte for byte.
 */
QString fixture(const QString& relPath)
{
    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    return (dataDir.isValid() ? dataDir.path(relPath) : QString());
}

/**
 * Drives the production entry point, the way the thumbnail loader does.
 */
QImage thumbnail(const QString& file)
{
    VideoThumbnailer thumbnailer;
    QImage           image;

    thumbnailer.setThumbnailSize(256);
    thumbnailer.generateThumbnail(file, image);

    return image;
}

/**
 * Drives the production entry point with the seek workaround enabled, so
 * for an h264 clip the scaled frame comes straight from decodeVideoFrame()
 * and its end-of-stream drain, without seek() re-decoding.
 */
QImage thumbnailWithoutSeek(const QString& file)
{
    VideoThumbnailer thumbnailer;
    QImage           image;

    thumbnailer.setThumbnailSize(256);
    thumbnailer.setWorkAroundIssues(true);
    thumbnailer.generateThumbnail(file, image);

    return image;
}

/**
 * The thumbnail shows the test pattern, not a black or blank frame:
 * the brightness spread over the whole image is wide.
 */
bool showsPicture(const QImage& image)
{
    if (image.isNull())
    {
        return false;
    }

    const QImage gray = image.convertToFormat(QImage::Format_Grayscale8);
    int          low  = 255;
    int          high = 0;

    for (int y = 0 ; y < gray.height() ; ++y)
    {
        for (int x = 0 ; x < gray.width() ; ++x)
        {
            const int value = qGray(gray.pixel(x, y));
            low             = qMin(low,  value);
            high            = qMax(high, value);
        }
    }

    return ((high - low) > 100);
}

/**
 * The synthetic clips encode the FFmpeg testsrc2 pattern, whose top strip
 * holds a blue-violet color bar; a null frame or the garbage of an empty
 * frame scaled by a failed drain does not reliably show it. The scan covers
 * a strip rather than one pixel, because the exact bar position after
 * scaling depends on the FFmpeg/Qt version.
 */
bool showsTestsrc2Bar(const QImage& image)
{
    if (image.size() != QSize(256, 256))
    {
        return false;
    }

    for (int y = 0 ; y < 32 ; ++y)
    {
        for (int x = 0 ; x < image.width() ; ++x)
        {
            const QRgb px = image.pixel(x, y);

            if ((qBlue(px) > 140) && (qBlue(px) > (qRed(px) + 40)))
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * The multi-frame-drain clip is solid green first, solid red last.
 */
bool isSolidRed(const QImage& image)
{
    if (image.size() != QSize(256, 256))
    {
        return false;
    }

    const QRgb px = image.pixel(128, 128);

    return ((qRed(px) > 140) && (qGreen(px) < 100) && (qBlue(px) < 100));
}

bool isSolidGreen(const QImage& image)
{
    if (image.size() != QSize(256, 256))
    {
        return false;
    }

    const QRgb px = image.pixel(128, 128);

    return ((qGreen(px) > 100) && (qRed(px) < 100) && (qBlue(px) < 100));
}

} // namespace

void VideoThumbnailerTest::testOrdinaryClip()
{
    const QString clip = fixture(QLatin1String("qtav/video/mpeg4.mp4"));

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));
    QVERIFY(showsPicture(thumbnail(clip)));
}

void VideoThumbnailerTest::testSingleFrameNeedsDecoderDrain()
{
    // One h264 frame whose SPS declares a reorder delay: the only video
    // frame stays inside the decoder until it is drained. The no-seek path
    // pins the end-of-stream drain in decodeVideoFrame() itself.

    const QString clip = fixture(QLatin1String("thumbnailer/single-frame-drain.mp4"));

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    const QImage image = thumbnailWithoutSeek(clip);

    QVERIFY(showsPicture(image));
    QVERIFY(showsTestsrc2Bar(image));
}

void VideoThumbnailerTest::testSingleFrameAudioFirst()
{
    // Same single reordered frame as above, but the video is stream 1: the
    // seek walk reaches the end of the stream holding that frame inside the
    // decoder and must drain it. The image must equal the thumbnail of the
    // video-first clip, which carries the identical frame.

    const QString expectedClip = fixture(QLatin1String("thumbnailer/single-frame-drain.mp4"));
    const QString clip         = fixture(QLatin1String("thumbnailer/audio-first-single-frame.mp4"));

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(expectedClip), qPrintable(expectedClip));
    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    const QImage expected = thumbnail(expectedClip);

    QVERIFY(showsPicture(expected));
    QCOMPARE(thumbnail(clip), expected);
}

void VideoThumbnailerTest::testLongNonVideoLeadIn()
{
    // More than 1000 audio packets precede the first video packet.

    const QString clip = fixture(QLatin1String("thumbnailer/audio-lead-in.mp4"));

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    const QImage image = thumbnail(clip);

    QVERIFY(showsPicture(image));
    QVERIFY(showsTestsrc2Bar(image));
}

void VideoThumbnailerTest::testUndecodableFile()
{
    // Needs no test data: runs everywhere.

    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString empty = dir.filePath(QLatin1String("empty.mp4"));

    QFile file(empty);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QVERIFY(thumbnail(empty).isNull());
}

void VideoThumbnailerTest::testNoVideoStream()
{
    // Needs no test data: runs everywhere. An audio-only file has no video
    // stream, so extraction must fail gracefully with a null thumbnail.

    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString wav = dir.filePath(QLatin1String("tone.wav"));

    QFile file(wav);
    QVERIFY(file.open(QIODevice::WriteOnly));

    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);

    const QByteArray pcm(800, char(0x80));   // 0.1 s of 8 bit mono silence at 8 kHz

    out.writeRawData("RIFF", 4);
    out << quint32(36 + pcm.size());
    out.writeRawData("WAVE", 4);
    out.writeRawData("fmt ", 4);
    out << quint32(16) << quint16(1) << quint16(1)
        << quint32(8000) << quint32(8000) << quint16(1) << quint16(8);
    out.writeRawData("data", 4);
    out << quint32(pcm.size());
    out.writeRawData(pcm.constData(), pcm.size());

    file.close();

    QVERIFY(thumbnail(wav).isNull());
}

void VideoThumbnailerTest::testMultiFrameDrainClip()
{
    // Two h264 frames whose SPS declares a reorder delay of 2, so frames
    // can still be buffered when the stream ends: the thumbnail must be a
    // real decoded frame (solid green or red), not the garbage of an empty
    // one. Which frame comes out first depends on the h264 decoder build
    // (native h264 buffers both until the drain, libopenh264 releases the
    // green one earlier); the drain keeping the last frame is pinned at
    // decoder level in videothumb_utest.

    const QString clip = fixture(QLatin1String("thumbnailer/multi-frame-drain.mp4"));

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    const QImage image = thumbnailWithoutSeek(clip);

    QVERIFY(!image.isNull());
    QVERIFY2(isSolidRed(image) || isSolidGreen(image), "the drain clip must yield a real frame, not a garbage one");
}
