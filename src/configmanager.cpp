#include "configmanager.h"
#include "logger.h"
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>

ConfigManager::ConfigManager(QObject *parent)
    : QObject(parent)
{
    m_configFilePath = getConfigPath() + "/config.txt";
    m_logPath = getConfigPath();  // Default log path
    loadConfig();
}

QString ConfigManager::getConfigPath()
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/tapo-view";
    QDir dir(configDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    return configDir;
}

QString ConfigManager::getSaveAllPath() const
{
    return m_saveAllPath;
}

void ConfigManager::setSaveAllPath(const QString &path)
{
    m_saveAllPath = path;
}

QString ConfigManager::getLogPath() const
{
    return m_logPath;
}

void ConfigManager::setLogPath(const QString &path)
{
    m_logPath = path;
}

int ConfigManager::getCameraCount() const
{
    return m_cameras.size();
}

void ConfigManager::clearCameras()
{
    m_cameras.clear();
}

void ConfigManager::addCamera(const CameraConfig &config)
{
    m_cameras.append(config);
}

void ConfigManager::removeCamera(int index)
{
    if (index >= 0 && index < m_cameras.size()) {
        m_cameras.removeAt(index);
    }
}

void ConfigManager::loadConfig()
{
    QFile file(m_configFilePath);
    if (!file.exists()) {
        createDefaultConfig();
        return;
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        LOG_ERROR(QString("Failed to open config file: %1").arg(m_configFilePath));
        createDefaultConfig();
        return;
    }
    
    LOG_INFO(QString("Loading configuration from: %1").arg(m_configFilePath));
    
    QTextStream in(&file);
    int cameraIndex = -1;
    CameraConfig currentConfig;
    bool inGlobalSection = false;
    
    m_cameras.clear();  // Start fresh
    
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        
        if (line.isEmpty() || line.startsWith("#")) {
            continue;
        }
        
        if (line == "[Global]") {
            // Save previous camera if any
            if (cameraIndex >= 0 && !currentConfig.name.isEmpty()) {
                m_cameras.append(currentConfig);
            }
            inGlobalSection = true;
            cameraIndex = -1;
            continue;
        }
        
        if (line.startsWith("[Camera")) {
            // Save previous camera if any
            if (cameraIndex >= 0 && !currentConfig.name.isEmpty()) {
                m_cameras.append(currentConfig);
            }
            cameraIndex = line.mid(7).remove(']').toInt() - 1;
            currentConfig = CameraConfig();
            inGlobalSection = false;
            continue;
        }
        
        int colonPos = line.indexOf(':');
        if (colonPos > 0) {
            QString key = line.left(colonPos).trimmed().toLower();
            QString value = line.mid(colonPos + 1).trimmed();
            
            if (inGlobalSection) {
                if (key == "saveallpath") {
                    m_saveAllPath = value;
                } else if (key == "logpath") {
                    m_logPath = value;
                }
            } else if (cameraIndex >= 0) {
                if (key == "name") {
                    currentConfig.name = value;
                } else if (key == "url" || key == "link") {
                    currentConfig.url = value;
                } else if (key == "username") {
                    currentConfig.username = value;
                } else if (key == "password") {
                    currentConfig.password = value;
                } else if (key == "savepath") {
                    currentConfig.savePath = value;
                }
            }
        }
    }
    
    // Save the last camera if valid
    if (cameraIndex >= 0 && !currentConfig.name.isEmpty()) {
        m_cameras.append(currentConfig);
    }
    
    file.close();
    LOG_INFO(QString("Configuration loaded successfully - %1 cameras").arg(m_cameras.size()));
}

void ConfigManager::saveConfig()
{
    QFile file(m_configFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        LOG_ERROR(QString("Failed to save config file: %1").arg(m_configFilePath));
        return;
    }
    
    QTextStream out(&file);
    out << "# Tapo View Configuration\n";
    out << "# Each camera has the following settings:\n";
    out << "# name: Display name for the camera\n";
    out << "# url: RTSP stream URL\n";
    out << "# username: Authentication username\n";
    out << "# password: Authentication password\n";
    out << "# savepath: Directory to save recordings\n\n";
    
    // Global settings section
    out << "[Global]\n";
    out << "saveallpath: " << m_saveAllPath << "\n";
    out << "logpath: " << m_logPath << "\n\n";
    
    // Write all cameras
    for (int i = 0; i < m_cameras.size(); ++i) {
        out << "[Camera" << (i + 1) << "]\n";
        out << "name: " << m_cameras[i].name << "\n";
        out << "url: " << m_cameras[i].url << "\n";
        out << "username: " << m_cameras[i].username << "\n";
        out << "password: " << m_cameras[i].password << "\n";
        out << "savepath: " << m_cameras[i].savePath << "\n\n";
    }
    
    file.close();
    LOG_INFO(QString("Configuration saved to: %1 - %2 cameras").arg(m_configFilePath).arg(m_cameras.size()));
}

CameraConfig ConfigManager::getCamera(int index) const
{
    if (index >= 0 && index < m_cameras.size()) {
        return m_cameras[index];
    }
    return CameraConfig();
}

void ConfigManager::setCamera(int index, const CameraConfig &config)
{
    // Extend the vector if needed
    while (m_cameras.size() <= index) {
        m_cameras.append(CameraConfig());
    }
    m_cameras[index] = config;
}

void ConfigManager::createDefaultConfig()
{
    // Empty default - user adds cameras manually
    m_cameras.clear();
    
    // Set default paths
    m_saveAllPath = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation) + "/tapo-view";
    m_logPath = getConfigPath();
    
    saveConfig();
    LOG_INFO("Created default configuration");
}
