#ifndef RECORDINGMANAGER_H
#define RECORDINGMANAGER_H

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QDateTime>
#include <QMap>
#include "cameraconfig.h"

class RecordingManager : public QObject
{
    Q_OBJECT

public:
    explicit RecordingManager(QObject *parent = nullptr);
    ~RecordingManager();
    
    void startRecording(int cameraIndex, const CameraConfig &config);
    void stopRecording(int cameraIndex);
    bool isRecording(int cameraIndex) const;
    
    void startRecordingAll(const QVector<CameraConfig> &configs);
    void stopRecordingAll();
    
    // For combined 4-pane recording
    void startCombinedRecording(const QVector<CameraConfig> &configs, const QString &savePath);
    void stopCombinedRecording();
    bool isCombinedRecording() const;

signals:
    void recordingStarted(int cameraIndex);
    void recordingStopped(int cameraIndex);
    void recordingError(int cameraIndex, const QString &error);
    void combinedRecordingStarted();
    void combinedRecordingStopped();

private slots:
    void onRecordingSegmentTimer();
    void onCombinedSegmentTimer();
    void onProcessError(QProcess::ProcessError error);
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    struct RecordingSession {
        QProcess *process;
        CameraConfig config;
        QDateTime startTime;
        QTimer *segmentTimer;
    };
    
    QMap<int, RecordingSession> m_recordings;
    QProcess *m_combinedProcess;
    QTimer *m_combinedTimer;
    QVector<CameraConfig> m_combinedConfigs;
    QString m_combinedSavePath;
    QDateTime m_combinedStartTime;
    
    QString generateFilename(const CameraConfig &config, const QDateTime &time) const;
    QString generateCombinedFilename(const QDateTime &time) const;
    void startRecordingProcess(int cameraIndex);
    void startCombinedProcess();
};

#endif // RECORDINGMANAGER_H
