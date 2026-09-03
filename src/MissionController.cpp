#include "MissionController.h"

#include <QDateTime>
#include <QtMath>

MissionController::MissionController(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(80);
    connect(&m_timer, &QTimer::timeout, this, &MissionController::updateTelemetry);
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
