/**
 * @file     : TelemetryReceiver.cpp
 * @brief    : Implements the worker-object UDP telemetry receiver.
 * @details  : Binds a QUdpSocket on an internally owned QThread, verifies
 * CRC16-CCITT checksums before accepting a packet, restarts a watchdog timer
 * on every valid frame, and emits linkLost()/telemetryReceived() signals that
 * are safe to consume from a different (e.g. GUI) thread.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#include "TelemetryReceiver.h"

#include <QThread>
#include <QUdpSocket>
#include <QTimer>
#include <QHostAddress>
#include <QtDebug>

TelemetryReceiver::TelemetryReceiver(QObject *parent)
    : QObject(parent)
    , m_workerThread(new QThread)
    , m_socket(new QUdpSocket(this))
    , m_watchdogTimer(new QTimer(this))
{
    Q_ASSERT_X(parent == nullptr, "TelemetryReceiver",
               "TelemetryReceiver must not be given a QObject parent; it manages its own worker thread");

    qRegisterMetaType<TelemetryFrame>("TelemetryFrame");

    m_watchdogTimer->setTimerType(Qt::PreciseTimer);
    m_watchdogTimer->setInterval(kWatchdogTimeoutMs);

    connect(m_socket, &QUdpSocket::readyRead, this, &TelemetryReceiver::handleReadyRead);
    connect(m_watchdogTimer, &QTimer::timeout, this, &TelemetryReceiver::handleWatchdogTimeout);

    m_workerThread->setObjectName(QStringLiteral("TelemetryReceiverThread"));
    moveToThread(m_workerThread);
    m_workerThread->start();
}

TelemetryReceiver::~TelemetryReceiver()
{
    if (QThread::currentThread() == m_workerThread) {
        qWarning("TelemetryReceiver destroyed from its own worker thread; skipping managed shutdown");
    } else {
        QMetaObject::invokeMethod(this, &TelemetryReceiver::stopListening, Qt::BlockingQueuedConnection);
    }

    m_workerThread->quit();
    m_workerThread->wait();
    delete m_workerThread;
}

quint64 TelemetryReceiver::droppedPacketCount() const noexcept
{
    return m_droppedPacketCount.load(std::memory_order_relaxed);
}

void TelemetryReceiver::startListening(quint16 port)
{
    Q_ASSERT(QThread::currentThread() == thread());

    if (m_socket->state() == QAbstractSocket::BoundState)
        stopListening();

    m_port = port;
    m_linkUp = false;
    m_droppedPacketCount.store(0, std::memory_order_relaxed);

    if (!m_socket->bind(QHostAddress::AnyIPv4, m_port, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        qWarning() << "TelemetryReceiver: failed to bind UDP port" << m_port << ":" << m_socket->errorString();
        return;
    }

    m_watchdogTimer->start();
}

void TelemetryReceiver::stopListening()
{
    Q_ASSERT(QThread::currentThread() == thread());

    m_watchdogTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->close();
}

void TelemetryReceiver::handleReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        const qint64 pendingSize = m_socket->pendingDatagramSize();
        if (pendingSize != static_cast<qint64>(sizeof(TelemetryPacket))) {
            m_socket->readDatagram(nullptr, 0); // wrong size; discard the malformed datagram
            m_droppedPacketCount.fetch_add(1, std::memory_order_relaxed);
            continue;
        }

        TelemetryPacket packet{};
        const qint64 bytesRead = m_socket->readDatagram(reinterpret_cast<char *>(&packet), sizeof(packet));
        if (bytesRead != static_cast<qint64>(sizeof(packet)) || !verifyChecksum(packet)) {
            m_droppedPacketCount.fetch_add(1, std::memory_order_relaxed);
            continue;
        }

        m_linkUp = true;
        m_watchdogTimer->start(); // valid packet resets the link watchdog window
        emit telemetryReceived(toFrame(packet));
    }
}

void TelemetryReceiver::handleWatchdogTimeout()
{
    m_linkUp = false;
    emit linkLost();
}

quint16 TelemetryReceiver::crc16Ccitt(const std::uint8_t *data, std::size_t length, quint16 seed)
{
    quint16 crc = seed;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= static_cast<quint16>(static_cast<quint16>(data[i]) << 8);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000u) ? static_cast<quint16>((crc << 1) ^ 0x1021)
                                   : static_cast<quint16>(crc << 1);
        }
    }
    return crc;
}

bool TelemetryReceiver::verifyChecksum(const TelemetryPacket &packet)
{
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(&packet);
    constexpr std::size_t payloadSize = sizeof(TelemetryPacket) - sizeof(TelemetryPacket::checksum);
    return crc16Ccitt(bytes, payloadSize) == packet.checksum;
}

TelemetryFrame TelemetryReceiver::toFrame(const TelemetryPacket &packet)
{
    TelemetryFrame frame;
    frame.sequenceNumber = packet.sequenceNumber;
    frame.timestampMs = packet.timestampMs;
    frame.latitude = packet.latitude;
    frame.longitude = packet.longitude;
    frame.altitudeMsl = packet.altitudeMsl;
    frame.indicatedAirspeed = packet.indicatedAirspeed;
    frame.groundSpeed = packet.groundSpeed;
    frame.verticalSpeed = packet.verticalSpeed;
    frame.heading = packet.heading;
    frame.pitch = packet.pitch;
    frame.roll = packet.roll;
    frame.nacelleAngle = packet.nacelleAngle;
    frame.batterySocPercent = packet.batterySocPercent;
    frame.busVoltage = packet.busVoltage;
    frame.currentDraw = packet.currentDraw;
    frame.flightPhase = packet.flightPhase;
    frame.linkStatus = packet.linkStatus;
    return frame;
}
