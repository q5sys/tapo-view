#ifndef VIDEOPANE_H
#define VIDEOPANE_H

#include <QWidget>
#include <QProcess>
#include <QTimer>
#include "cameraconfig.h"

// Simple class to manage an mpv video window (separate window)
class VideoPane : public QObject
{
    Q_OBJECT

public:
    explicit VideoPane(int index, QObject *parent = nullptr);
    ~VideoPane();
    
    void setConfig(const CameraConfig &config);
    CameraConfig getConfig() const;
    int getIndex() const { return m_index; }
    void setIndex(int index) { m_index = index; }
    
    void startStream();
    void stopStream();
    bool isStreaming() const;
    QString getCameraName() const;

signals:
    void streamError(int index, const QString &error);
    void streamConnected(int index);
    void streamDisconnected(int index);

private slots:
    void onProcessStarted();
    void onProcessError(QProcess::ProcessError error);
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessReadyRead();

private:
    int m_index;
    CameraConfig m_config;
    QProcess *m_process;
    bool m_isStreaming;
    bool m_isConnected;
    
    QString urlEncode(const QString &str) const;
};

#endif // VIDEOPANE_H
