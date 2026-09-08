/**
 * @file     : TelemetryReceiver.h
 * @brief    : Declares the UDP telemetry receiver worker for eVTOL telemetry.
 * @details  : Defines the packed wire-format TelemetryPacket, the unpacked
 * TelemetryFrame delivered across threads, and the self-threaded
 * TelemetryReceiver that validates CRC16-CCITT checksums, watches for lost
 * link via a watchdog timer, and forwards validated frames as Qt signals.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#pragma once

#include <QObject>
#include <QMetaType>
#include <atomic>
#include <cstdint>

class QThread;
class QUdpSocket;
class QTimer;

// Wire format for a single UDP telemetry datagram. Packed to match the sender's byte layout exactly.
#pragma pack(push, 1)
struct TelemetryPacket
{
    quint32 sequenceNumber;
    quint64 timestampMs;
    float latitude;
    float longitude;
    float altitudeMsl;
    float indicatedAirspeed;
    float groundSpeed;
    float verticalSpeed;
    float heading;
    float pitch;
    float roll;
    float nacelleAngle;
    float batterySocPercent;
    float busVoltage;
    float currentDraw;
    quint8 flightPhase;
    quint8 linkStatus;
    quint16 checksum; // CRC16-CCITT over all preceding bytes
};
#pragma pack(pop)

static_assert(sizeof(TelemetryPacket) == 68, "TelemetryPacket must match the documented wire layout exactly");

// Unpacked, natural-alignment telemetry sample delivered across threads via queued signals.
struct TelemetryFrame
{
    quint32 sequenceNumber = 0;
    quint64 timestampMs = 0;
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
    quint8 flightPhase = 0;
    quint8 linkStatus = 0;
};

Q_DECLARE_METATYPE(TelemetryFrame)

// Worker-object UDP telemetry receiver. Runs entirely on an internally owned QThread;
// the object itself (and its socket/timer children) are moved onto that thread, so no
// subclass of QThread and no override of run() is involved.
//
// TelemetryReceiver must be constructed with parent == nullptr: it manages its own
// thread affinity and a QObject with an external parent cannot be moved between threads.
class TelemetryReceiver final : public QObject
{
    Q_OBJECT

public:
    static constexpr quint16 kDefaultPort = 14550;

    explicit TelemetryReceiver(QObject *parent = nullptr);
    ~TelemetryReceiver() override;

    TelemetryReceiver(const TelemetryReceiver &) = delete;
    TelemetryReceiver &operator=(const TelemetryReceiver &) = delete;

    quint64 droppedPacketCount() const noexcept;

public slots:
    void startListening(quint16 port = kDefaultPort);
    void stopListening();

signals:
    void telemetryReceived(const TelemetryFrame &frame);
    void linkLost();

private slots:
    void handleReadyRead();
    void handleWatchdogTimeout();

private:
    static quint16 crc16Ccitt(const std::uint8_t *data, std::size_t length, quint16 seed = 0xFFFF);
    static bool verifyChecksum(const TelemetryPacket &packet);
    static TelemetryFrame toFrame(const TelemetryPacket &packet);

    static constexpr int kWatchdogTimeoutMs = 400;

    QThread *m_workerThread;
    QUdpSocket *m_socket;
    QTimer *m_watchdogTimer;
    quint16 m_port = kDefaultPort;
    bool m_linkUp = false;
    std::atomic<quint64> m_droppedPacketCount{0};
};
