/**
 * @file     : MissionController.cpp
 * @brief    : Implements the eVTOL mission state machine.
 * @details  : Simulates departure/arrival telemetry on an 80ms timer, tracks
 * UTM clearance and safety-gate state, monitors 4D trajectory conformance
 * against a corridor derived from great-circle waypoints, and evaluates
 * energy-based diversion feasibility against a mandatory touchdown reserve.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#include "MissionController.h"

#include <QDateTime>
#include <QThread>
#include <QtMath>
#include <algorithm>
#include <cmath>

MissionController::MissionController(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(80);
    connect(&m_timer, &QTimer::timeout, this, &MissionController::updateTelemetry);
    m_resolutionTimer.setSingleShot(true);
    connect(&m_resolutionTimer, &QTimer::timeout, this, &MissionController::handleResolutionTimeout);
    configureOperation();
    appendEvent(QStringLiteral("System initialized; UTM link available"));
}

QString MissionController::operation() const { return m_operation; }
QString MissionController::phaseName() const { return m_phases.at(m_phaseIndex).name; }
int MissionController::phaseIndex() const { return m_phaseIndex; }
int MissionController::phaseCount() const { return m_phases.size(); }
double MissionController::phaseProgress() const { return m_phaseProgress; }
double MissionController::altitude() const { return m_altitude; }
double MissionController::groundSpeed() const { return m_groundSpeed; }
double MissionController::verticalSpeed() const { return m_verticalSpeed; }
double MissionController::battery() const { return m_battery; }
double MissionController::heading() const { return m_heading; }
double MissionController::routeProgress() const { return m_routeProgress; }
bool MissionController::running() const { return m_running; }
bool MissionController::paused() const { return m_paused; }
bool MissionController::utmConnected() const { return m_utmConnected; }
bool MissionController::clearanceGranted() const { return m_clearanceGranted; }
QString MissionController::clearanceId() const { return m_clearanceId; }
QString MissionController::riskLevel() const { return m_riskLevel; }
QString MissionController::advisory() const { return m_advisory; }
QStringList MissionController::eventLog() const { return m_eventLog; }
MissionController::ConformanceStatus MissionController::conformanceStatus() const noexcept { return m_conformanceStatus; }
double MissionController::lateralDeviationMeters() const noexcept { return m_lateralDeviationMeters; }
double MissionController::verticalDeviationFeet() const noexcept { return m_verticalDeviationFeet; }
double MissionController::busVoltage() const noexcept { return m_busVoltage; }
double MissionController::currentDraw() const noexcept { return m_currentDraw; }
double MissionController::instantaneousPowerWatts() const noexcept { return m_busVoltage * m_currentDraw; }
bool MissionController::divertRecommended() const noexcept { return m_divertRecommended; }
QString MissionController::divertReason() const { return m_divertReason; }

QVariantList MissionController::phases() const
{
    QVariantList result;
    for (int index = 0; index < m_phases.size(); ++index) {
        QVariantMap phase;
        phase.insert(QStringLiteral("name"), m_phases.at(index).name);
        phase.insert(QStringLiteral("objective"), m_phases.at(index).objective);
        const bool complete = index < m_phaseIndex
                              || (index == m_phaseIndex && m_phaseProgress >= 1.0);
        phase.insert(QStringLiteral("state"), complete ? QStringLiteral("complete")
                                                        : index == m_phaseIndex ? QStringLiteral("active")
                                                                                : QStringLiteral("pending"));
        result.append(phase);
    }
    return result;
}

QVariantList MissionController::checklist() const
{
    const bool ready = m_clearanceGranted && m_utmConnected;
    return {
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Flight controls self-test")},
                    {QStringLiteral("complete"), true}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Energy reserve verified")},
                    {QStringLiteral("complete"), m_battery >= 30.0}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("ASTM F3548 UTM link")},
                    {QStringLiteral("complete"), m_utmConnected}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Operational intent authorized")},
                    {QStringLiteral("complete"), m_clearanceGranted}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Safety gates satisfied")},
                    {QStringLiteral("complete"), ready && m_riskLevel == QStringLiteral("NOMINAL")}}
    };
}

void MissionController::selectOperation(const QString &operation)
{
    if (m_running || (operation != QStringLiteral("Departure") && operation != QStringLiteral("Arrival"))
        || operation == m_operation) {
        return;
    }

    m_operation = operation;
    configureOperation();
    appendEvent(QStringLiteral("Operation changed to %1").arg(operation));
    emit operationChanged();
    emit phaseChanged();
    emit telemetryChanged();
    emit checklistChanged();
}

void MissionController::requestClearance()
{
    if (!m_utmConnected) {
        m_advisory = QStringLiteral("Clearance blocked: restore UTM link");
        m_riskLevel = QStringLiteral("CAUTION");
        appendEvent(QStringLiteral("UTM clearance request rejected: link unavailable"));
        emit safetyChanged();
        return;
    }

    m_clearanceGranted = true;
    m_clearanceId = QStringLiteral("UTM-%1-%2")
                        .arg(m_operation == QStringLiteral("Departure") ? QStringLiteral("DEP") : QStringLiteral("ARR"))
                        .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("hhmmss")));
    m_advisory = QStringLiteral("Clearance active; mission may commence");
    m_riskLevel = QStringLiteral("NOMINAL");
    appendEvent(QStringLiteral("Operational intent authorized: %1").arg(m_clearanceId));
    emit clearanceChanged();
    emit safetyChanged();
    emit checklistChanged();
}

void MissionController::startMission()
{
    if (!m_clearanceGranted || !m_utmConnected || m_battery < 30.0
        || m_riskLevel == QStringLiteral("HOLD")) {
        m_riskLevel = QStringLiteral("CAUTION");
        m_advisory = QStringLiteral("Start inhibited: clearance, link, or reserve gate open");
        appendEvent(QStringLiteral("Mission start inhibited by safety gate"));
        emit safetyChanged();
        return;
    }

    if (m_phaseIndex == m_phases.size() - 1 && m_phaseProgress >= 1.0)
        return;

    m_running = true;
    m_paused = false;
    m_timer.start();
    m_advisory = QStringLiteral("%1 sequence active").arg(m_operation);
    appendEvent(QStringLiteral("%1 sequence started").arg(m_operation));
    emit runningChanged();
    emit safetyChanged();
}

void MissionController::togglePause()
{
    if (!m_running)
        return;

    m_paused = !m_paused;
    m_paused ? m_timer.stop() : m_timer.start();
    m_advisory = m_paused ? QStringLiteral("Mission paused by operator")
                          : QStringLiteral("Mission sequence active");
    appendEvent(m_paused ? QStringLiteral("Operator pause engaged") : QStringLiteral("Operator pause released"));
    emit runningChanged();
    emit safetyChanged();
}

void MissionController::resetMission()
{
    m_timer.stop();
    m_running = false;
    m_paused = false;
    m_clearanceGranted = false;
    m_clearanceId.clear();
    m_riskLevel = QStringLiteral("NOMINAL");
    m_advisory = QStringLiteral("Awaiting operational clearance");
    configureOperation();
    updateSafetyState();
    appendEvent(QStringLiteral("Mission reset to initial state"));
    emit phaseChanged();
    emit telemetryChanged();
    emit runningChanged();
    emit clearanceChanged();
    emit safetyChanged();
    emit checklistChanged();
}

void MissionController::setUtmConnected(bool connected)
{
    if (m_utmConnected == connected)
        return;

    m_utmConnected = connected;
    appendEvent(connected ? QStringLiteral("UTM service link restored")
                          : QStringLiteral("UTM service link lost"));
    if (!connected && m_running)
        initiateSafetyHold();
    updateSafetyState();
    emit connectivityChanged();
    emit checklistChanged();
}

void MissionController::initiateSafetyHold()
{
    if (!m_running)
        return;

    m_timer.stop();
    m_running = false;
    m_paused = false;
    m_verticalSpeed = 0.0;
    m_groundSpeed *= 0.35;
    m_riskLevel = QStringLiteral("HOLD");
    m_advisory = QStringLiteral("Safety hold active; stabilize and await resolution");
    appendEvent(QStringLiteral("Safety hold commanded"));
    emit telemetryChanged();
    emit runningChanged();
    emit safetyChanged();
    emit checklistChanged();
}

void MissionController::configureOperation()
{
    m_phaseIndex = 0;
    m_phaseProgress = 0.0;
    m_routeProgress = 0.0;
    m_heading = m_operation == QStringLiteral("Departure") ? 82.0 : 264.0;
    m_battery = m_operation == QStringLiteral("Departure") ? 96.0 : 58.0;

    if (m_operation == QStringLiteral("Departure")) {
        m_phases = {
            {QStringLiteral("Preflight"), QStringLiteral("Validate vehicle and vertiport readiness")},
            {QStringLiteral("UTM clearance"), QStringLiteral("Authorize operational intent and corridor")},
            {QStringLiteral("Vertical lift"), QStringLiteral("Climb vertically through the protected volume")},
            {QStringLiteral("Wing transition"), QStringLiteral("Convert lift from rotors to forward flight")},
            {QStringLiteral("Corridor climb"), QStringLiteral("Join the assigned departure corridor")},
            {QStringLiteral("Handoff"), QStringLiteral("Transfer to en-route operational control")}
        };
        m_altitude = 0.0;
        m_groundSpeed = 0.0;
        m_verticalSpeed = 0.0;
    } else {
        m_phases = {
            {QStringLiteral("Inbound"), QStringLiteral("Track arrival corridor and energy state")},
            {QStringLiteral("UTM clearance"), QStringLiteral("Reserve vertiport approach volume")},
            {QStringLiteral("Approach"), QStringLiteral("Descend on the authorized arrival path")},
            {QStringLiteral("Hover transition"), QStringLiteral("Convert from wing-borne to rotor-borne flight")},
            {QStringLiteral("Vertical descent"), QStringLiteral("Descend inside the final protected volume")},
            {QStringLiteral("Landing secured"), QStringLiteral("Confirm touchdown and propulsion safe state")}
        };
        m_altitude = 460.0;
        m_groundSpeed = 118.0;
        m_verticalSpeed = -1.8;
    }

    configureCorridor();
    m_resolutionTimer.stop();
    m_conformanceStatus = ConformanceStatus::Nominal;
    m_lateralDeviationMeters = 0.0;
    m_verticalDeviationFeet = 0.0;
    m_divertRecommended = false;
    m_divertReason.clear();
}

void MissionController::configureCorridor()
{
    // Downtown Manhattan Heliport <-> East 34th Street Heliport, matching the GCS map overlay.
    QList<CorridorWaypoint4D> departureWaypoints = {
        {40.7012, -74.0090, 0.0, 0},
        {40.7128, -74.0060, 1500.0, 0},
        {40.7484, -73.9857, 1700.0, 0},
        {40.7423, -73.9718, 0.0, 0}
    };

    QList<CorridorWaypoint4D> waypoints = departureWaypoints;
    if (m_operation != QStringLiteral("Departure"))
        std::reverse(waypoints.begin(), waypoints.end());

    constexpr qint64 kAssumedTransitDurationMs = 10 * 60 * 1000;
    m_corridorWaypoints = stampSchedule(waypoints, QDateTime::currentMSecsSinceEpoch(), kAssumedTransitDurationMs);
}


void MissionController::updateTelemetry()
{
    m_phaseProgress = qMin(1.0, m_phaseProgress + 0.012);
    const double overallProgress = (m_phaseIndex + m_phaseProgress) / m_phases.size();
    m_routeProgress = overallProgress * 100.0;
    m_battery = qMax(18.0, m_battery - 0.012);

    if (m_operation == QStringLiteral("Departure")) {
        m_altitude = interpolate(0.0, 520.0, qBound(0.0, (overallProgress - 0.25) / 0.65, 1.0));
        m_groundSpeed = interpolate(0.0, 132.0, qBound(0.0, (overallProgress - 0.38) / 0.5, 1.0));
        m_verticalSpeed = m_phaseIndex == 2 ? 4.8 : m_phaseIndex == 4 ? 2.2 : 0.0;
    } else {
        m_altitude = interpolate(460.0, 0.0, qBound(0.0, (overallProgress - 0.18) / 0.78, 1.0));
        m_groundSpeed = interpolate(118.0, 0.0, qBound(0.0, (overallProgress - 0.15) / 0.72, 1.0));
        m_verticalSpeed = m_phaseIndex == 2 ? -2.6 : m_phaseIndex == 4 ? -1.4 : 0.0;
    }

    m_heading += qSin(overallProgress * 9.0) * 0.08;
    updateSafetyState();
    emit telemetryChanged();

    if (m_phaseProgress >= 1.0)
        advancePhase();
}

void MissionController::advancePhase()
{
    appendEvent(QStringLiteral("Phase complete: %1").arg(m_phases.at(m_phaseIndex).name));
    if (m_phaseIndex == m_phases.size() - 1) {
        m_timer.stop();
        m_running = false;
        m_advisory = QStringLiteral("%1 sequence complete").arg(m_operation);
        appendEvent(QStringLiteral("%1 operation completed").arg(m_operation));
        emit phaseChanged();
        emit runningChanged();
        emit safetyChanged();
        return;
    }

    ++m_phaseIndex;
    m_phaseProgress = 0.0;
    appendEvent(QStringLiteral("Phase active: %1").arg(m_phases.at(m_phaseIndex).name));
    emit phaseChanged();
}

void MissionController::appendEvent(const QString &message)
{
    m_eventLog.prepend(QStringLiteral("%1  %2")
                           .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("HH:mm:ss")), message));
    while (m_eventLog.size() > 30)
        m_eventLog.removeLast();
    emit eventLogChanged();
}

void MissionController::updateSafetyState()
{
    const QString previousRisk = m_riskLevel;
    const QString previousAdvisory = m_advisory;

    if (!m_utmConnected) {
        m_riskLevel = QStringLiteral("CAUTION");
        m_advisory = QStringLiteral("UTM link unavailable; mission start inhibited");
    } else if (m_battery < 30.0) {
        m_riskLevel = QStringLiteral("CAUTION");
        m_advisory = QStringLiteral("Energy reserve below dispatch threshold");
    } else if (m_riskLevel != QStringLiteral("HOLD")) {
        m_riskLevel = QStringLiteral("NOMINAL");
        if (m_running)
            m_advisory = QStringLiteral("%1 sequence active").arg(m_operation);
    }

    if (previousRisk != m_riskLevel || previousAdvisory != m_advisory)
        emit safetyChanged();
}

double MissionController::interpolate(double start, double end, double progress)
{
    return start + (end - start) * progress;
}

void MissionController::setBusVoltage(double voltage)
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (qFuzzyCompare(m_busVoltage, voltage))
        return;
    m_busVoltage = voltage;
    emit powerChanged();
}

void MissionController::setCurrentDraw(double current)
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (qFuzzyCompare(m_currentDraw, current))
        return;
    m_currentDraw = current;
    emit powerChanged();
}

/** @brief Compares current position/altitude/time against the active corridor. */
void MissionController::checkTrajectoryConformance(double currentLat, double currentLon, double currentAlt, qint64 currentTimeMs)
{
    Q_ASSERT(QThread::currentThread() == thread());

    if (m_corridorWaypoints.size() < 2 || m_conformanceStatus == ConformanceStatus::NonConforming)
        return;

    int segmentIndex = 0;
    for (int i = 0; i < m_corridorWaypoints.size() - 1; ++i) {
        if (currentTimeMs >= m_corridorWaypoints.at(i).timeMs)
            segmentIndex = i;
    }

    const CorridorWaypoint4D &start = m_corridorWaypoints.at(segmentIndex);
    const CorridorWaypoint4D &end = m_corridorWaypoints.at(segmentIndex + 1);

    m_lateralDeviationMeters = std::abs(crossTrackDistanceMeters(currentLat, currentLon,
                                                                  start.latitude, start.longitude,
                                                                  end.latitude, end.longitude));

    const qint64 segmentDurationMs = end.timeMs - start.timeMs;
    const double timeFraction = segmentDurationMs > 0
        ? qBound(0.0, static_cast<double>(currentTimeMs - start.timeMs) / static_cast<double>(segmentDurationMs), 1.0)
        : 0.0;
    const double expectedAltitudeFeet = interpolate(start.altitudeFeet, end.altitudeFeet, timeFraction);
    m_verticalDeviationFeet = std::abs(currentAlt - expectedAltitudeFeet);

    const bool withinBounds = m_lateralDeviationMeters <= kLateralConformanceLimitMeters
                            && m_verticalDeviationFeet <= kVerticalConformanceLimitFeet;

    if (withinBounds) {
        if (m_conformanceStatus == ConformanceStatus::ContingencyAlert) {
            m_resolutionTimer.stop();
            m_conformanceStatus = ConformanceStatus::Nominal;
            appendEvent(QStringLiteral("Trajectory conformance restored within resolution window"));
            emit conformanceChanged();
        }
        return;
    }

    if (m_conformanceStatus == ConformanceStatus::Nominal) {
        m_conformanceStatus = ConformanceStatus::ContingencyAlert;
        m_resolutionTimer.start(kResolutionWindowMs);
        appendEvent(QStringLiteral("Trajectory deviation detected: lateral %1 m, vertical %2 ft; resolution window started")
                        .arg(m_lateralDeviationMeters, 0, 'f', 1)
                        .arg(m_verticalDeviationFeet, 0, 'f', 1));
    }
    emit conformanceChanged();
}

void MissionController::handleResolutionTimeout()
{
    if (m_conformanceStatus != ConformanceStatus::ContingencyAlert)
        return;

    m_conformanceStatus = ConformanceStatus::NonConforming;
    appendEvent(QStringLiteral("Non-conformance declared: corridor deviation unresolved after %1 s")
                    .arg(kResolutionWindowMs / 1000));
    emit conformanceChanged();
    emit nonConformanceDeclared();
}

double MissionController::estimateEnergyRequiredPercent(double distanceKm, double headwindKnots) const
{
    constexpr double kBaseConsumptionPercentPerKm = 0.6;
    const double windFactor = qBound(0.5, 1.0 + headwindKnots / 100.0, 1.8);
    return qMax(0.0, distanceKm) * kBaseConsumptionPercentPerKm * windFactor;
}

/** @brief Checks whether the primary/alternate vertiport is reachable with mandatory reserve. */
void MissionController::evaluateDiversionFeasibility(double remainingSoc, double distanceToDestKm, double distanceToAlternateKm, double headwindKnots)
{
    Q_ASSERT(QThread::currentThread() == thread());

    const double energyToDestPercent = estimateEnergyRequiredPercent(distanceToDestKm, headwindKnots);
    const double energyToAlternatePercent = estimateEnergyRequiredPercent(distanceToAlternateKm, headwindKnots);

    const double projectedSocAtDest = remainingSoc - energyToDestPercent;
    const double projectedSocAtAlternate = remainingSoc - energyToAlternatePercent;

    const bool destinationReachableWithReserve = projectedSocAtDest >= kMandatoryReserveSocPercent;
    const bool alternateReachableWithReserve = projectedSocAtAlternate >= kMandatoryReserveSocPercent;
    const bool shouldDivert = !destinationReachableWithReserve;

    if (shouldDivert == m_divertRecommended)
        return;

    m_divertRecommended = shouldDivert;
    if (m_divertRecommended) {
        m_divertReason = alternateReachableWithReserve
            ? QStringLiteral("Primary vertiport unreachable with mandatory reserve; divert to alternate")
            : QStringLiteral("Primary vertiport unreachable with mandatory reserve; alternate also below reserve");
        appendEvent(QStringLiteral("Energy safety gate: %1 (projected dest SoC %2%, alt SoC %3%)")
                        .arg(m_divertReason)
                        .arg(projectedSocAtDest, 0, 'f', 1)
                        .arg(projectedSocAtAlternate, 0, 'f', 1));
    } else {
        m_divertReason.clear();
        appendEvent(QStringLiteral("Energy safety gate: primary vertiport reachable with mandatory reserve"));
    }
    emit divertRecommendedChanged();
}

double MissionController::haversineDistanceMeters(double lat1, double lon1, double lat2, double lon2)
{
    constexpr double kEarthRadiusMeters = 6371000.0;
    const double phi1 = qDegreesToRadians(lat1);
    const double phi2 = qDegreesToRadians(lat2);
    const double dPhi = qDegreesToRadians(lat2 - lat1);
    const double dLambda = qDegreesToRadians(lon2 - lon1);

    const double a = qSin(dPhi / 2.0) * qSin(dPhi / 2.0)
                    + qCos(phi1) * qCos(phi2) * qSin(dLambda / 2.0) * qSin(dLambda / 2.0);
    return kEarthRadiusMeters * 2.0 * qAtan2(qSqrt(a), qSqrt(1.0 - a));
}

double MissionController::bearingRadians(double lat1, double lon1, double lat2, double lon2)
{
    const double phi1 = qDegreesToRadians(lat1);
    const double phi2 = qDegreesToRadians(lat2);
    const double dLambda = qDegreesToRadians(lon2 - lon1);

    const double y = qSin(dLambda) * qCos(phi2);
    const double x = qCos(phi1) * qSin(phi2) - qSin(phi1) * qCos(phi2) * qCos(dLambda);
    return qAtan2(y, x);
}

/** @brief Signed lateral distance from point (lat,lon) to the great-circle segment lat1/lon1 -> lat2/lon2. */
double MissionController::crossTrackDistanceMeters(double lat, double lon, double lat1, double lon1, double lat2, double lon2)
{
    constexpr double kEarthRadiusMeters = 6371000.0;
    const double angularDist13 = haversineDistanceMeters(lat1, lon1, lat, lon) / kEarthRadiusMeters;
    const double bearing13 = bearingRadians(lat1, lon1, lat, lon);
    const double bearing12 = bearingRadians(lat1, lon1, lat2, lon2);

    return qAsin(qSin(angularDist13) * qSin(bearing13 - bearing12)) * kEarthRadiusMeters;
}

/** @brief Assigns each waypoint a timestamp proportional to its cumulative great-circle distance. */
QList<MissionController::CorridorWaypoint4D> MissionController::stampSchedule(QList<CorridorWaypoint4D> waypoints, qint64 startMs, qint64 durationMs)
{
    if (waypoints.isEmpty())
        return waypoints;

    QList<double> cumulativeDistance;
    cumulativeDistance.append(0.0);
    double totalDistance = 0.0;
    for (int i = 1; i < waypoints.size(); ++i) {
        totalDistance += haversineDistanceMeters(waypoints.at(i - 1).latitude, waypoints.at(i - 1).longitude,
                                                  waypoints.at(i).latitude, waypoints.at(i).longitude);
        cumulativeDistance.append(totalDistance);
    }

    for (int i = 0; i < waypoints.size(); ++i) {
        const double fraction = totalDistance > 0.0 ? cumulativeDistance.at(i) / totalDistance : 0.0;
        waypoints[i].timeMs = startMs + static_cast<qint64>(fraction * static_cast<double>(durationMs));
    }
    return waypoints;
}
