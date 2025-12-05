#include "logger.h"
#include <QStandardPaths>
#include <iostream>

Logger& Logger::instance()
{
    static Logger instance;
    return instance;
}

Logger::Logger()
    : m_fileOpen(false)
{
    // Default log path
    m_logPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/tapo-view";
    openLogFile();
}

Logger::~Logger()
{
    closeLogFile();
}

void Logger::setLogPath(const QString &path)
{
    QMutexLocker locker(&m_mutex);
    
    if (path != m_logPath) {
        closeLogFile();
        m_logPath = path;
        openLogFile();
    }
}

QString Logger::getLogPath() const
{
    return m_logPath;
}

void Logger::openLogFile()
{
    if (m_logPath.isEmpty()) {
        return;
    }
    
    QDir dir(m_logPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    QString logFileName = m_logPath + "/tapo-view.log";
    m_logFile.setFileName(logFileName);
    
    if (m_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        m_logStream.setDevice(&m_logFile);
        m_fileOpen = true;
        
        // Write startup marker
        QString startMsg = QString("\n=== Tapo View Started at %1 ===\n")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        m_logStream << startMsg;
        m_logStream.flush();
    }
}

void Logger::closeLogFile()
{
    if (m_fileOpen) {
        m_logStream.flush();
        m_logFile.close();
        m_fileOpen = false;
    }
}

void Logger::log(const QString &message, const QString &level)
{
    QMutexLocker locker(&m_mutex);
    
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString formattedMessage = QString("[%1] [%2] %3").arg(timestamp, level, message);
    
    // Output to stdout
    std::cout << formattedMessage.toStdString() << std::endl;
    
    // Write to file
    writeToFile(formattedMessage);
    
    // Emit signal for UI
    emit logMessage(formattedMessage);
}

void Logger::writeToFile(const QString &formattedMessage)
{
    if (m_fileOpen) {
        m_logStream << formattedMessage << "\n";
        m_logStream.flush();
    }
}

void Logger::info(const QString &message)
{
    log(message, "INFO");
}

void Logger::warning(const QString &message)
{
    log(message, "WARNING");
}

void Logger::error(const QString &message)
{
    log(message, "ERROR");
}

void Logger::debug(const QString &message)
{
    log(message, "DEBUG");
}
