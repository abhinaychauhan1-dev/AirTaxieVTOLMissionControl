/**
 * @file     : MissionController.h
 * @brief    : Declares the eVTOL mission state machine exposed to QML.
 * @details  : Owns departure/arrival phase sequencing, telemetry simulation,
 * UTM clearance and safety-gate state, 4D trajectory conformance monitoring,
 * and energy/diversion feasibility checks. Serves as the single "mission"
 * context property bound into the Qt Quick UI.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

/**
 * @brief Central mission domain object driving the GCS UI.
 * @details All state mutation happens through the Q_INVOKABLE operator
 * commands below; Q_PROPERTY getters expose read-only snapshots to QML via
 * the NOTIFY signals declared alongside each property.
 */
class MissionController final : public QObject
{
    Q_OBJECT

public:
    /** @brief 4D trajectory conformance state per ASTM F3548-style monitoring. */
    enum class ConformanceStatus { Nominal, ContingencyAlert, NonConforming };
    Q_ENUM(ConformanceStatus)

    Q_PROPERTY(QString operation READ operation NOTIFY operationChanged)
    Q_PROPERTY(QString phaseName READ phaseName NOTIFY phaseChanged)
    Q_PROPERTY(int phaseIndex READ phaseIndex NOTIFY phaseChanged)
    Q_PROPERTY(int phaseCount READ phaseCount CONSTANT)
    Q_PROPERTY(double phaseProgress READ phaseProgress NOTIFY telemetryChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY telemetryChanged)
    Q_PROPERTY(double groundSpeed READ groundSpeed NOTIFY telemetryChanged)
    Q_PROPERTY(double verticalSpeed READ verticalSpeed NOTIFY telemetryChanged)
    Q_PROPERTY(double battery READ battery NOTIFY telemetryChanged)
    Q_PROPERTY(double heading READ heading NOTIFY telemetryChanged)
    Q_PROPERTY(double routeProgress READ routeProgress NOTIFY telemetryChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY runningChanged)
    Q_PROPERTY(bool utmConnected READ utmConnected NOTIFY connectivityChanged)
    Q_PROPERTY(bool clearanceGranted READ clearanceGranted NOTIFY clearanceChanged)
    Q_PROPERTY(QString clearanceId READ clearanceId NOTIFY clearanceChanged)
    Q_PROPERTY(QString riskLevel READ riskLevel NOTIFY safetyChanged)
    Q_PROPERTY(QString advisory READ advisory NOTIFY safetyChanged)
    Q_PROPERTY(QVariantList phases READ phases NOTIFY phaseChanged)
    Q_PROPERTY(QVariantList checklist READ checklist NOTIFY checklistChanged)
    Q_PROPERTY(QStringList eventLog READ eventLog NOTIFY eventLogChanged)
    Q_PROPERTY(ConformanceStatus conformanceStatus READ conformanceStatus NOTIFY conformanceChanged)
    Q_PROPERTY(double lateralDeviationMeters READ lateralDeviationMeters NOTIFY conformanceChanged)
    Q_PROPERTY(double verticalDeviationFeet READ verticalDeviationFeet NOTIFY conformanceChanged)
    Q_PROPERTY(double busVoltage READ busVoltage WRITE setBusVoltage NOTIFY powerChanged)
    Q_PROPERTY(double currentDraw READ currentDraw WRITE setCurrentDraw NOTIFY powerChanged)
    Q_PROPERTY(double instantaneousPowerWatts READ instantaneousPowerWatts NOTIFY powerChanged)
    Q_PROPERTY(bool divertRecommended READ divertRecommended NOTIFY divertRecommendedChanged)
    Q_PROPERTY(QString divertReason READ divertReason NOTIFY divertRecommendedChanged)

    explicit MissionController(QObject *parent = nullptr);

    // Property getters; see the Q_PROPERTY declarations above for the QML-facing contract.
    QString operation() const;
    QString phaseName() const;
    int phaseIndex() const;
    int phaseCount() const;
    double phaseProgress() const;
    double altitude() const;
    double groundSpeed() const;
    double verticalSpeed() const;
    double battery() const;
    double heading() const;
    double routeProgress() const;
    bool running() const;
    bool paused() const;
    bool utmConnected() const;
    bool clearanceGranted() const;
    QString clearanceId() const;
    QString riskLevel() const;
    QString advisory() const;
    QVariantList phases() const;
    QVariantList checklist() const;
    QStringList eventLog() const;
    ConformanceStatus conformanceStatus() const noexcept;
    double lateralDeviationMeters() const noexcept;
    double verticalDeviationFeet() const noexcept;
    double busVoltage() const noexcept;
    double currentDraw() const noexcept;
    double instantaneousPowerWatts() const noexcept;
    bool divertRecommended() const noexcept;
    QString divertReason() const;

    // Operator commands invoked from the QML crew-control panel.
    Q_INVOKABLE void selectOperation(const QString &operation);
    Q_INVOKABLE void requestClearance();
    Q_INVOKABLE void startMission();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void resetMission();
    Q_INVOKABLE void setUtmConnected(bool connected);
    Q_INVOKABLE void initiateSafetyHold();

    // Telemetry ingestion hooks (e.g. from TelemetryReceiver) feeding the energy safety gate.
    Q_INVOKABLE void setBusVoltage(double voltage);
    Q_INVOKABLE void setCurrentDraw(double current);

    /** @brief Updates lateral/vertical deviation against the active 4D corridor. */
    Q_INVOKABLE void checkTrajectoryConformance(double currentLat, double currentLon, double currentAlt, qint64 currentTimeMs);
    /** @brief Recomputes whether the primary vertiport is reachable with mandatory reserve. */
    Q_INVOKABLE void evaluateDiversionFeasibility(double remainingSoc, double distanceToDestKm, double distanceToAlternateKm, double headwindKnots);

signals:
    void operationChanged();
    void phaseChanged();
    void telemetryChanged();
    void runningChanged();
    void connectivityChanged();
    void clearanceChanged();
    void safetyChanged();
    void checklistChanged();
    void eventLogChanged();
    void conformanceChanged();
    void nonConformanceDeclared();
    void powerChanged();
    void divertRecommendedChanged();

private:
    /** @brief One entry in the departure/arrival mission-sequence rail. */
    struct PhaseDefinition {
        QString name;
        QString objective;
    };

    /** @brief A scheduled point on the active 4D operational-intent corridor. */
    struct CorridorWaypoint4D {
        double latitude = 0.0;
        double longitude = 0.0;
        double altitudeFeet = 0.0;
        qint64 timeMs = 0;
    };

    void configureOperation();
    void configureCorridor();
    void updateTelemetry();
    void advancePhase();
    void appendEvent(const QString &message);
    void updateSafetyState();
    void handleResolutionTimeout();
    double estimateEnergyRequiredPercent(double distanceKm, double headwindKnots) const;
    static double interpolate(double start, double end, double progress);
    // Great-circle helpers used by checkTrajectoryConformance() for cross-track deviation.
    static double haversineDistanceMeters(double lat1, double lon1, double lat2, double lon2);
    static double bearingRadians(double lat1, double lon1, double lat2, double lon2);
    static double crossTrackDistanceMeters(double lat, double lon, double lat1, double lon1, double lat2, double lon2);
    static QList<CorridorWaypoint4D> stampSchedule(QList<CorridorWaypoint4D> waypoints, qint64 startMs, qint64 durationMs);

    QTimer m_timer;
    QString m_operation = QStringLiteral("Departure");
    QList<PhaseDefinition> m_phases;
    int m_phaseIndex = 0;
    double m_phaseProgress = 0.0;
    double m_altitude = 0.0;
    double m_groundSpeed = 0.0;
    double m_verticalSpeed = 0.0;
    double m_battery = 96.0;
    double m_heading = 82.0;
    double m_routeProgress = 0.0;
    bool m_running = false;
    bool m_paused = false;
    bool m_utmConnected = true;
    bool m_clearanceGranted = false;
    QString m_clearanceId;
    QString m_riskLevel = QStringLiteral("NOMINAL");
    QString m_advisory = QStringLiteral("Awaiting operational clearance");
    QStringList m_eventLog;

    static constexpr double kLateralConformanceLimitMeters = 50.0;
    static constexpr double kVerticalConformanceLimitFeet = 100.0;
    static constexpr int kResolutionWindowMs = 15000; // Time allowed to return to corridor before NonConforming.
    static constexpr double kMandatoryReserveSocPercent = 20.0; // Minimum touchdown reserve for diversion checks.

    QTimer m_resolutionTimer;
    QList<CorridorWaypoint4D> m_corridorWaypoints;
    ConformanceStatus m_conformanceStatus = ConformanceStatus::Nominal;
    double m_lateralDeviationMeters = 0.0;
    double m_verticalDeviationFeet = 0.0;
    double m_busVoltage = 0.0;
    double m_currentDraw = 0.0;
    bool m_divertRecommended = false;
    QString m_divertReason;
};
