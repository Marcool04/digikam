/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-05
 * Description : an unit-test to check video thumbnail extraction
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "videothumb_utest.h"

// Qt includes

#include <QImage>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QStringList>
#include <QTest>
#include <QTemporaryDir>

// FFMpeg includes

extern "C"
{
#include <libavcodec/avcodec.h>
}

// Local includes

#include "digikam_debug.h"
#include "dtestdatadir.h"
#include "videothumbdecoder.h"
#include "videothumbnailer.h"
#include "videothumbwriter.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(VideoThumbTest)

namespace
{

QStringList capturedLogs;

void captureMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    Q_UNUSED(type)
    Q_UNUSED(context)

    capturedLogs.append(msg);
    qt_message_output(type, context, msg);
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

} // namespace

void VideoThumbTest::testUnknownDurationIsZeroSeconds()
{
    if (!avcodec_find_decoder(AV_CODEC_ID_PNG))
    {
        QSKIP("FFmpeg was built without the PNG decoder; skipping the unknown-duration test.");
    }

    // FFmpeg opens single-image files as one-frame streams and reports
    // their duration as AV_NOPTS_VALUE (unknown).

    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    QString path = dir.filePath(QLatin1String("unknown-duration.png"));
    QImage frame(64, 48, QImage::Format_RGB32);
    frame.fill(Qt::blue);
    QVERIFY2(frame.save(path, "PNG"), "Cannot create the PNG fixture");

    VideoThumbDecoder decoder(path);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the PNG fixture");
    QCOMPARE(decoder.getDuration(), 0);
}

void VideoThumbTest::testThumbnailFromUnknownDurationFile()
{
    if (!avcodec_find_decoder(AV_CODEC_ID_PNG))
    {
        QSKIP("FFmpeg was built without the PNG decoder; skipping the unknown-duration thumbnail test.");
    }

    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    QString path = dir.filePath(QLatin1String("unknown-duration.png"));
    QImage frame(64, 48, QImage::Format_RGB32);
    frame.fill(Qt::blue);
    QVERIFY2(frame.save(path, "PNG"), "Cannot create the PNG fixture");

    VideoThumbnailer thumbnailer;
    QImage image;
    thumbnailer.setThumbnailSize(256);
    thumbnailer.generateThumbnail(path, image);

    qCDebug(DIGIKAM_TESTS_LOG) << "Thumbnail size:" << image.size();

    QVERIFY2(!image.isNull(), "Cannot extract a thumbnail from the PNG fixture");
}

void VideoThumbTest::testThumbnailFromVideo()
{
    QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"))
                        .path(QLatin1String("qtav/video/mpeg4.mp4"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping real-video thumbnail test.");
    }

    VideoThumbDecoder decoder(path);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the test video");
    QVERIFY2(decoder.getDuration() > 0, "The test video reports no duration");

    VideoThumbnailer thumbnailer;
    QImage image;
    thumbnailer.setThumbnailSize(256);
    thumbnailer.generateThumbnail(path, image);

    qCDebug(DIGIKAM_TESTS_LOG) << "Thumbnail size:" << image.size();

    QVERIFY2(!image.isNull(), "Cannot extract a thumbnail from the test video");
}

void VideoThumbTest::testPacketSearchBudgetExhausted()
{
    // audio-lead-in.mp4 holds ~75 KB of audio packets before the first
    // video packet: a 64 KB budget trips BudgetExhausted (no drain, no
    // frame, budget log line), the default budget decodes the clip.

    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    const QString clip = (dataDir.isValid() ? dataDir.path(QLatin1String("thumbnailer/audio-lead-in.mp4"))
                                             : QString());

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    VideoThumbDecoder smallBudgetDecoder(clip);
    QVERIFY2(smallBudgetDecoder.getInitialized(), "FFmpeg cannot decode the test video");
    smallBudgetDecoder.setPacketSearchBudget(64 * 1024);

    QLoggingCategory::setFilterRules(QLatin1String("digikam.general=true"));
    qInstallMessageHandler(&captureMessageHandler);
    capturedLogs.clear();

    const bool frameFound = smallBudgetDecoder.decodeVideoFrame();

    qInstallMessageHandler(nullptr);
    QLoggingCategory::setFilterRules(QString());

    QVERIFY2(!frameFound, "a budget below the audio lead-in must not find a frame");

    bool budgetLogSeen = false;

    for (const QString& msg : std::as_const(capturedLogs))
    {
        // the log text is emitted by getVideoPacket() in videothumbdecoder_p.cpp

        if (msg.contains(QLatin1String("No video packet after skipping")))
        {
            budgetLogSeen = true;
        }
    }

    QVERIFY2(budgetLogSeen, "the budget trip must be logged");

    VideoThumbDecoder defaultBudgetDecoder(clip);
    QVERIFY2(defaultBudgetDecoder.getInitialized(), "FFmpeg cannot decode the test video");
    QVERIFY2(defaultBudgetDecoder.decodeVideoFrame(), "the default budget must decode the clip");
}

void VideoThumbTest::testDrainKeepsLastFrame()
{
    // multi-frame-drain.mp4 holds two h264 frames (solid green, then solid
    // red) whose SPS declares a reorder delay, so frames can still be
    // buffered when the stream ends. Decoders differ in when they release
    // the first frame (native h264 only at the drain, libopenh264 earlier),
    // so decode repeatedly and require the LAST frame to be the red one.

    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    const QString clip = (dataDir.isValid() ? dataDir.path(QLatin1String("thumbnailer/multi-frame-drain.mp4"))
                                             : QString());

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    VideoThumbDecoder decoder(clip);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the test video");

    VideoThumbWriter writer;
    QImage           lastImage;
    int              frames = 0;

    while (decoder.decodeVideoFrame())
    {
        VideoFrame videoFrame;
        decoder.getScaledVideoFrame(256, false, videoFrame);

        QImage image;
        writer.writeFrame(videoFrame, image);

        QVERIFY2(!image.isNull(), "a decoded frame must scale to an image");

        lastImage = image;
        ++frames;

        QVERIFY2(frames <= 64, "decodeVideoFrame did not reach the end of the stream");
    }

    QVERIFY2(frames >= 1, "the clip must yield at least one frame");
    QVERIFY2(isSolidRed(lastImage), "the drain must keep the last (red) frame, not the first (green)");
}

void VideoThumbTest::testSeekAfterDrainStillDecodes()
{
    // single-frame-drain.mp4 holds one reordered frame: decodeVideoFrame()
    // drains it at stream end and leaves the decoder in drain mode. A
    // following seek() must flush the decoder (flush-before-resend) and
    // still recover the frame.

    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    const QString clip = (dataDir.isValid() ? dataDir.path(QLatin1String("thumbnailer/single-frame-drain.mp4"))
                                             : QString());

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    VideoThumbDecoder decoder(clip);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the test video");
    QVERIFY2(decoder.decodeVideoFrame(), "the single frame must drain at stream end");

    decoder.seek(0);

    VideoFrame     videoFrame;
    VideoThumbWriter writer;
    QImage         image;

    decoder.getScaledVideoFrame(256, false, videoFrame);
    writer.writeFrame(videoFrame, image);

    QVERIFY2(!image.isNull(), "seek() after a drain must flush the decoder and decode again");
}

void VideoThumbTest::testSeekWalkDrainsAtStreamEnd()
{
    // audio-first-single-frame.mp4 carries the same single reordered frame,
    // but as stream 1: the seek walk reaches stream end with the frame held
    // inside the decoder and must drain it. Without the drain the walk logs
    // "Seeking in video failed" and leaves an empty frame.

    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    const QString clip = (dataDir.isValid() ? dataDir.path(QLatin1String("thumbnailer/audio-first-single-frame.mp4"))
                                             : QString());

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    VideoThumbDecoder decoder(clip);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the test video");
    QVERIFY2(decoder.decodeVideoFrame(), "the pre-seek decode must drain the single frame");

    decoder.seek(0);

    VideoFrame       videoFrame;
    VideoThumbWriter writer;
    QImage           image;

    decoder.getScaledVideoFrame(256, false, videoFrame);
    writer.writeFrame(videoFrame, image);

    // The walk may find no new frame when the seek lands at or past the only
    // video packet (decoder-dependent): the retained pre-seek frame must
    // still scale to a valid image.

    QVERIFY2(!image.isNull(), "seek() at stream end must leave a valid frame");
}

void VideoThumbTest::testSeekWalkRecoversFrameOnDrainClip()
{
    // multi-frame-drain.mp4 holds two h264 frames whose SPS declares a reorder
    // delay. Under libopenh264 the walk finds no frame before stream end, so
    // only the EOS drain recovers one: this clip is the one that distinguishes
    // unfixed code on that decoder (the audio-first slot covers native h264).

    const DTestDataDir dataDir = DTestDataDir::TestData(QString::fromUtf8("core/tests/video"));

    const QString clip = (dataDir.isValid() ? dataDir.path(QLatin1String("thumbnailer/multi-frame-drain.mp4"))
                                             : QString());

    if (clip.isEmpty())
    {
        QSKIP("digiKam test data is not available");
    }

    QVERIFY2(QFileInfo::exists(clip), qPrintable(clip));

    VideoThumbDecoder decoder(clip);
    QVERIFY2(decoder.getInitialized(), "FFmpeg cannot decode the test video");
    QVERIFY2(decoder.decodeVideoFrame(), "the pre-seek decode must yield a frame");

    decoder.seek(0);

    VideoFrame       videoFrame;
    VideoThumbWriter writer;
    QImage           image;

    decoder.getScaledVideoFrame(256, false, videoFrame);
    writer.writeFrame(videoFrame, image);

    QVERIFY2(!image.isNull(), "seek() on the drain clip must leave a valid frame");
}

#include "moc_videothumb_utest.cpp"
