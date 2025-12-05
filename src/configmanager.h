#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QObject>
#include <QVector>
#include "cameraconfig.h"

class ConfigManager : public QObject
{
    Q_OBJECT

public:
    explicit ConfigManager(QObject *parent = nullptr);
    
    void loadConfig();
    void saveConfig();
    
    CameraConfig getCamera(int index) const;
    void setCamera(int index, const CameraConfig &config);
    int getCameraCount() const;
    void clearCameras();
    void addCamera(const CameraConfig &config);
    void removeCamera(int index);
    
    // Global settings
    QString getSaveAllPath() const;
    void setSaveAllPath(const QString &path);
    
    QString getLogPath() const;
    void setLogPath(const QString &path);
    
    static QString getConfigPath();
    
private:
    QVector<CameraConfig> m_cameras;
    QString m_configFilePath;
    QString m_saveAllPath;
    QString m_logPath;
    
    void createDefaultConfig();
};

#endif // CONFIGMANAGER_H
