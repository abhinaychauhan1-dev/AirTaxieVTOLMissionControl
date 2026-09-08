/**
 * @file     : FlightDataRecorder.cpp
 * @brief    : Implements the flight data recorder / replay engine.
 * @details  : recordFrame() is wait-free (atomics-only ring buffer push) so
 * it is safe to call from a real-time control loop on any thread; a periodic
 * drain hands completed batches to a dedicated writer thread that performs
 * qCompress + QFile I/O. Replay parses a previously recorded log and re-emits
 * frames on a wall-clock-anchored playback timer.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#include "FlightDataRecorder.h"

#include <QThread>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QtDebug>
#include <algorithm>

namespace {
constexpr quint32 kFileMagic = 0x46445231; // 'FDR1'
constexpr quint32 kFileVersion = 1;
constexpr auto kStreamVersion = QDataStream::Qt_6_5;
}

QDataStream &operator<<(QDataStream &out, const FlightDataFrame &frame)
{
    out << frame.timestampMs << frame.latitude << frame.longitude << frame.altitudeMsl
        << frame.indicatedAirspeed << frame.groundSpeed << frame.verticalSpeed << frame.heading
        << frame.pitch << frame.roll << frame.nacelleAngle << frame.batterySocPercent
        << frame.busVoltage << frame.currentDraw << frame.utmConnected << frame.activePhase
        << frame.warnings;
    return out;
}

QDataStream &operator>>(QDataStream &in, FlightDataFrame &frame)
{
    in >> frame.timestampMs >> frame.latitude >> frame.longitude >> frame.altitudeMsl
       >> frame.indicatedAirspeed >> frame.groundSpeed >> frame.verticalSpeed >> frame.heading
       >> frame.pitch >> frame.roll >> frame.nacelleAngle >> frame.batterySocPercent
       >> frame.busVoltage >> frame.currentDraw >> frame.utmConnected >> frame.activePhase
       >> frame.warnings;
    return in;
}

FlightDataRecorderWriter::FlightDataRecorderWriter(QObject *parent)
    : QObject(parent)
{
}

void FlightDataRecorderWriter::openLog(const QString &path, const QString &missionId)
{
    if (m_file.isOpen())
        m_file.close();

    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "FlightDataRecorder: failed to open log file" << path << m_file.errorString();
        return;
    }

    QDataStream out(&m_file);
    out.setVersion(kStreamVersion);
    out << kFileMagic << kFileVersion << missionId;
    m_file.flush();
}

void FlightDataRecorderWriter::appendFrames(const QVector<FlightDataFrame> &batch)
{
    if (!m_file.isOpen() || batch.isEmpty())
        return;

    QByteArray raw;
    QDataStream rawStream(&raw, QIODevice::WriteOnly);
    rawStream.setVersion(kStreamVersion);
    for (const FlightDataFrame &frame : batch)
        rawStream << frame;

    const QByteArray compressed = qCompress(raw, 6);

    QDataStream out(&m_file);
    out.setVersion(kStreamVersion);
    out << static_cast<quint32>(compressed.size());
    m_file.write(compressed);
    m_file.flush();
}

void FlightDataRecorderWriter::closeLog()
{
    if (m_file.isOpen())
        m_file.close();
}

FlightDataRecorder::FlightDataRecorder(QObject *parent)
    : QObject(parent)
    , m_writerThread(new QThread)
    , m_writer(new FlightDataRecorderWriter)
{
    qRegisterMetaType<FlightDataFrame>("FlightDataFrame");
    qRegisterMetaType<QVector<FlightDataFrame>>("QVector<FlightDataFrame>");

    m_writer->moveToThread(m_writerThread);
    m_writerThread->setObjectName(QStringLiteral("FlightDataRecorderWriterThread"));

    connect(this, &FlightDataRecorder::requestOpenLog, m_writer, &FlightDataRecorderWriter::openLog);
    connect(this, &FlightDataRecorder::requestAppendFrames, m_writer, &FlightDataRecorderWriter::appendFrames);
    connect(this, &FlightDataRecorder::requestCloseLog, m_writer, &FlightDataRecorderWriter::closeLog);

    m_writerThread->start();

    m_drainTimer.setInterval(kDrainIntervalMs);
    connect(&m_drainTimer, &QTimer::timeout, this, &FlightDataRecorder::handleDrainTimeout);

    m_replayTimer.setInterval(kReplayTickIntervalMs);
    connect(&m_replayTimer, &QTimer::timeout, this, &FlightDataRecorder::handleReplayTick);
}

FlightDataRecorder::~FlightDataRecorder()
{
    stopRecording();

    m_writerThread->quit();
    m_writerThread->wait();
    delete m_writer;
    delete m_writerThread;
}

FlightDataRecorder::Mode FlightDataRecorder::mode() const noexcept { return m_mode; }
qreal FlightDataRecorder::replaySpeed() const noexcept { return m_replaySpeed; }
qint64 FlightDataRecorder::replayPositionMs() const noexcept { return m_replayPositionMs; }

qint64 FlightDataRecorder::replayDurationMs() const noexcept
{
    return m_replayFrames.isEmpty() ? 0 : (m_replayFrames.last().timestampMs - m_replayFrames.first().timestampMs);
}

quint64 FlightDataRecorder::droppedFrameCount() const noexcept
{
    return m_droppedFrameCount.load(std::memory_order_relaxed);
}

void FlightDataRecorder::recordFrame(const FlightDataFrame &frame)
{
    if (!m_recordingActive.load(std::memory_order_acquire))
        return;

    const quint64 writeIdx = m_writeIndex.load(std::memory_order_relaxed);
    const quint64 readIdx = m_readIndex.load(std::memory_order_acquire);
    if (writeIdx - readIdx >= kRingCapacity) {
        m_droppedFrameCount.fetch_add(1, std::memory_order_relaxed); // ring full; never block the caller
        return;
    }

    m_ringBuffer[writeIdx % kRingCapacity] = frame;
    m_writeIndex.store(writeIdx + 1, std::memory_order_release);
}

QString FlightDataRecorder::buildLogFilePath(const QString &missionId)
{
    const QString sanitizedMissionId = QString(missionId.isEmpty() ? QStringLiteral("UNSPECIFIED") : missionId)
                                            .replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
    const QString isoStamp = QDateTime::currentDateTimeUtc().toString(Qt::ISODate).replace(QLatin1Char(':'), QLatin1Char('-'));
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/flight_logs");
    QDir().mkpath(directory);
    return QStringLiteral("%1/%2_%3.fdr").arg(directory, sanitizedMissionId, isoStamp);
}

void FlightDataRecorder::startRecording(const QString &missionId)
{
    if (m_mode == Mode::Recording)
        stopRecording();
    m_replayTimer.stop();

    m_missionId = missionId;
    m_activeLogPath = buildLogFilePath(missionId);

    m_writeIndex.store(0, std::memory_order_relaxed);
    m_readIndex.store(0, std::memory_order_relaxed);
    m_droppedFrameCount.store(0, std::memory_order_relaxed);
    m_lastReportedDroppedCount = 0;

    emit requestOpenLog(m_activeLogPath, m_missionId);

    m_recordingActive.store(true, std::memory_order_release);
    m_mode = Mode::Recording;
    m_drainTimer.start();
    emit modeChanged();
}

void FlightDataRecorder::stopRecording()
{
    if (m_mode != Mode::Recording)
        return;

    m_recordingActive.store(false, std::memory_order_release);
    m_drainTimer.stop();
    drainRingBuffer();
    emit requestCloseLog();

    m_mode = Mode::Idle;
    emit modeChanged();
}

bool FlightDataRecorder::loadReplay(const QString &filePath)
{
    if (m_mode == Mode::Recording)
        stopRecording();
    m_replayTimer.stop();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QDataStream in(&file);
    in.setVersion(kStreamVersion);

    quint32 magic = 0;
    quint32 version = 0;
    QString missionId;
    in >> magic >> version >> missionId;
    if (magic != kFileMagic || version != kFileVersion)
        return false;

    QVector<FlightDataFrame> frames;
    while (!in.atEnd()) {
        quint32 blockSize = 0;
        in >> blockSize;
        if (in.status() != QDataStream::Ok || blockSize == 0)
            break;

        QByteArray compressed(static_cast<int>(blockSize), Qt::Uninitialized);
        if (in.readRawData(compressed.data(), static_cast<int>(blockSize)) != static_cast<int>(blockSize))
            break;

        const QByteArray raw = qUncompress(compressed);
        QDataStream blockStream(raw);
        blockStream.setVersion(kStreamVersion);
        while (!blockStream.atEnd()) {
            FlightDataFrame frame;
            blockStream >> frame;
            frames.append(frame);
        }
    }
    file.close();

    if (frames.isEmpty())
        return false;

    m_replayFrames = frames;
    m_missionId = missionId;
    m_replayCursor = 0;
    m_replayPositionMs = m_replayFrames.first().timestampMs;
    m_replayAnchorPositionMs = m_replayPositionMs;
    m_replayWallClockAnchorMs = QDateTime::currentMSecsSinceEpoch();
    m_replaySpeed = 1.0;
    m_mode = Mode::Replaying;

    m_replayTimer.start();
    emit modeChanged();
    emit replaySpeedChanged();
    emit replayLoaded();
    emit replayPositionChanged(m_replayPositionMs);
    return true;
}

void FlightDataRecorder::setReplaySpeed(qreal multiplier)
{
    const qreal clamped = qMax<qreal>(0.0, multiplier);
    if (qFuzzyCompare(clamped + 1.0, m_replaySpeed + 1.0))
        return;

    // Re-anchor the wall clock so a speed change never causes a position jump.
    m_replayAnchorPositionMs = m_replayPositionMs;
    m_replayWallClockAnchorMs = QDateTime::currentMSecsSinceEpoch();
    m_replaySpeed = clamped;

    if (m_mode == Mode::Replaying && m_replaySpeed > 0.0)
        m_replayTimer.start();
    else
        m_replayTimer.stop();

    emit replaySpeedChanged();
}

void FlightDataRecorder::seekReplay(qint64 timestampMs)
{
    if (m_mode != Mode::Replaying || m_replayFrames.isEmpty())
        return;

    const qint64 clamped = qBound(m_replayFrames.first().timestampMs, timestampMs, m_replayFrames.last().timestampMs);
    m_replayCursor = static_cast<int>(std::distance(
        m_replayFrames.begin(),
        std::lower_bound(m_replayFrames.begin(), m_replayFrames.end(), clamped,
                          [](const FlightDataFrame &frame, qint64 value) { return frame.timestampMs < value; })));

    m_replayPositionMs = clamped;
    m_replayAnchorPositionMs = clamped;
    m_replayWallClockAnchorMs = QDateTime::currentMSecsSinceEpoch();

    if (m_replayCursor < m_replayFrames.size())
        emit telemetryFrameReady(m_replayFrames.at(m_replayCursor)); // immediate scrub feedback
    emit replayPositionChanged(m_replayPositionMs);
}

void FlightDataRecorder::handleDrainTimeout()
{
    drainRingBuffer();
}

void FlightDataRecorder::drainRingBuffer()
{
    const quint64 writeIdx = m_writeIndex.load(std::memory_order_acquire);
    quint64 readIdx = m_readIndex.load(std::memory_order_relaxed);

    if (readIdx != writeIdx) {
        QVector<FlightDataFrame> batch;
        batch.reserve(static_cast<int>(qMin<quint64>(writeIdx - readIdx, kRingCapacity)));
        while (readIdx != writeIdx) {
            batch.append(m_ringBuffer[readIdx % kRingCapacity]);
            ++readIdx;
        }
        m_readIndex.store(readIdx, std::memory_order_release);
        emit requestAppendFrames(batch);
    }

    const quint64 dropped = m_droppedFrameCount.load(std::memory_order_relaxed);
    if (dropped != m_lastReportedDroppedCount) {
        m_lastReportedDroppedCount = dropped;
        emit droppedFrameCountChanged();
    }
}

void FlightDataRecorder::handleReplayTick()
{
    if (m_mode != Mode::Replaying || m_replaySpeed <= 0.0 || m_replayFrames.isEmpty())
        return;

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const qint64 wallElapsedMs = nowMs - m_replayWallClockAnchorMs;
    const qint64 target = m_replayAnchorPositionMs + static_cast<qint64>(static_cast<qreal>(wallElapsedMs) * m_replaySpeed);
    const qint64 lastFrameMs = m_replayFrames.last().timestampMs;

    advanceReplayTo(qMin(target, lastFrameMs));

    if (m_replayPositionMs >= lastFrameMs) {
        m_replayTimer.stop();
        emit replayFinished();
    }
}

void FlightDataRecorder::advanceReplayTo(qint64 targetTimestampMs)
{
    while (m_replayCursor < m_replayFrames.size() && m_replayFrames.at(m_replayCursor).timestampMs <= targetTimestampMs) {
        emit telemetryFrameReady(m_replayFrames.at(m_replayCursor));
        ++m_replayCursor;
    }
    m_replayPositionMs = targetTimestampMs;
    emit replayPositionChanged(m_replayPositionMs);
}
