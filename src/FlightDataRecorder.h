/**
 * @file     : FlightDataRecorder.h
 * @brief    : Declares the asynchronous flight data recorder / replay engine.
 * @details  : Defines FlightDataFrame (the full-frame telemetry sample),
 * FlightDataRecorderWriter (the background compression/disk-I/O worker), and
 * FlightDataRecorder itself, which buffers frames in a lock-free SPSC ring
 * buffer so the real-time control loop is never blocked by disk I/O, and
 * replays recorded logs at 1x/2x/4x or paused speed through the same
 * telemetryFrameReady() signal used by live producers.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QTimer>
#include <QFile>
#include <QMetaType>
#include <array>
#include <atomic>
#include <cstdint>

class QThread;

// Full-frame telemetry sample persisted by the FDR and replayed identically to live data.
struct FlightDataFrame
{
    qint64 timestampMs = 0;
    double latitude = 0.0;
    double longitude = 0.0;
    double altitudeMsl = 0.0;
    double indicatedAirspeed = 0.0;
    double groundSpeed = 0.0;
    double verticalSpeed = 0.0;
    double heading = 0.0;
    double pitch = 0.0;
    double roll = 0.0;
    double nacelleAngle = 0.0;
    double batterySocPercent = 0.0;
    double busVoltage = 0.0;
    double currentDraw = 0.0;
    bool utmConnected = false;
    QString activePhase;
    QString warnings;
};

Q_DECLARE_METATYPE(FlightDataFrame)

QDataStream &operator<<(QDataStream &out, const FlightDataFrame &frame);
QDataStream &operator>>(QDataStream &in, FlightDataFrame &frame);

// Background writer: owns the log QFile and performs all compression/disk I/O off the
// recording hot path. Lives on FlightDataRecorder's internal worker thread; every slot is
// reached only via queued connections, so it never touches the ring buffer directly.
class FlightDataRecorderWriter final : public QObject
{
    Q_OBJECT

public:
    explicit FlightDataRecorderWriter(QObject *parent = nullptr);

public slots:
    void openLog(const QString &path, const QString &missionId);
    void appendFrames(const QVector<FlightDataFrame> &batch);
    void closeLog();

private:
    QFile m_file;
};

// Deterministic, asynchronous flight data recorder / replay engine.
//
// Recording: recordFrame() is the single-producer entry point for the real-time control
// loop. It only ever touches a fixed-capacity, atomics-based SPSC ring buffer, so it is
// wait-free and can never block on disk I/O. A periodic drain on the recorder's own thread
// copies completed frames out of the ring buffer and hands them, batched, to a dedicated
// writer worker thread which compresses (qCompress) and appends them to the log file.
//
// Replay: loadReplay() parses a previously recorded log synchronously (bounded, user
// initiated) and then a QTimer-driven playback clock re-emits the same telemetryFrameReady()
// signal used implicitly by live producers, at 1x/2x/4x speed or paused (speed == 0) with
// arbitrary seek/scrub support.
class FlightDataRecorder final : public QObject
{
    Q_OBJECT

public:
    enum class Mode { Idle, Recording, Replaying };
    Q_ENUM(Mode)

    Q_PROPERTY(Mode mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(qreal replaySpeed READ replaySpeed NOTIFY replaySpeedChanged)
    Q_PROPERTY(qint64 replayPositionMs READ replayPositionMs NOTIFY replayPositionChanged)
    Q_PROPERTY(qint64 replayDurationMs READ replayDurationMs NOTIFY replayLoaded)
    Q_PROPERTY(quint64 droppedFrameCount READ droppedFrameCount NOTIFY droppedFrameCountChanged)

    explicit FlightDataRecorder(QObject *parent = nullptr);
    ~FlightDataRecorder() override;

    FlightDataRecorder(const FlightDataRecorder &) = delete;
    FlightDataRecorder &operator=(const FlightDataRecorder &) = delete;

    Mode mode() const noexcept;
    qreal replaySpeed() const noexcept;
    qint64 replayPositionMs() const noexcept;
    qint64 replayDurationMs() const noexcept;
    quint64 droppedFrameCount() const noexcept;

    // Single-producer hot-path entry point; safe to call at 10 Hz from any one real-time
    // thread regardless of which thread this object itself lives on.
    void recordFrame(const FlightDataFrame &frame);

public slots:
    Q_INVOKABLE void startRecording(const QString &missionId);
    Q_INVOKABLE void stopRecording();
    Q_INVOKABLE bool loadReplay(const QString &filePath);
    Q_INVOKABLE void setReplaySpeed(qreal multiplier);
    Q_INVOKABLE void seekReplay(qint64 timestampMs);

signals:
    void modeChanged();
    void replaySpeedChanged();
    void replayPositionChanged(qint64 timestampMs);
    void replayLoaded();
    void replayFinished();
    void droppedFrameCountChanged();
    void telemetryFrameReady(const FlightDataFrame &frame);

    // Internal, queued to the writer worker thread.
    void requestOpenLog(const QString &path, const QString &missionId);
    void requestAppendFrames(const QVector<FlightDataFrame> &batch);
    void requestCloseLog();

private slots:
    void handleDrainTimeout();
    void handleReplayTick();

private:
    static constexpr std::size_t kRingCapacity = 1024; // ~102 s of buffering at 10 Hz
    static constexpr int kDrainIntervalMs = 100;
    static constexpr int kReplayTickIntervalMs = 50;

    void drainRingBuffer();
    void advanceReplayTo(qint64 targetTimestampMs);
    static QString buildLogFilePath(const QString &missionId);

    QThread *m_writerThread;
    FlightDataRecorderWriter *m_writer;
    QTimer m_drainTimer;
    QTimer m_replayTimer;

    std::array<FlightDataFrame, kRingCapacity> m_ringBuffer;
    std::atomic<quint64> m_writeIndex{0};
    std::atomic<quint64> m_readIndex{0};
    std::atomic<quint64> m_droppedFrameCount{0};
    std::atomic<bool> m_recordingActive{false};
    quint64 m_lastReportedDroppedCount = 0;

    Mode m_mode = Mode::Idle;
    QString m_missionId;
    QString m_activeLogPath;

    QVector<FlightDataFrame> m_replayFrames;
    int m_replayCursor = 0;
    qreal m_replaySpeed = 1.0;
    qint64 m_replayPositionMs = 0;
    qint64 m_replayAnchorPositionMs = 0;
    qint64 m_replayWallClockAnchorMs = 0;
};
