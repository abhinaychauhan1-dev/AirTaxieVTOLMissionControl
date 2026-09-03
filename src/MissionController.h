#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class MissionController final : public QObject
{
    Q_OBJECT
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

public:
    explicit MissionController(QObject *parent = nullptr);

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

    Q_INVOKABLE void selectOperation(const QString &operation);
    Q_INVOKABLE void requestClearance();
    Q_INVOKABLE void startMission();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void resetMission();
    Q_INVOKABLE void setUtmConnected(bool connected);
    Q_INVOKABLE void initiateSafetyHold();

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

private:
    struct PhaseDefinition {
        QString name;
        QString objective;
    };

    void configureOperation();
    void updateTelemetry();
    void advancePhase();
    void appendEvent(const QString &message);
    void updateSafetyState();
    static double interpolate(double start, double end, double progress);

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
};
