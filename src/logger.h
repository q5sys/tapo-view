#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>
#include <QDir>

class Logger : public QObject
{
    Q_OBJECT

public:
    static Logger& instance();
    
    void setLogPath(const QString &path);
    QString getLogPath() const;
    
    void log(const QString &message, const QString &level = "INFO");
    void info(const QString &message);
    void warning(const QString &message);
    void error(const QString &message);
    void debug(const QString &message);
    
signals:
    void logMessage(const QString &message);

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    void writeToFile(const QString &formattedMessage);
    void openLogFile();
    void closeLogFile();
    
    QString m_logPath;
    QFile m_logFile;
    QTextStream m_logStream;
    QMutex m_mutex;
    bool m_fileOpen;
};

// Convenience macros
#define LOG_INFO(msg) Logger::instance().info(msg)
#define LOG_WARNING(msg) Logger::instance().warning(msg)
#define LOG_ERROR(msg) Logger::instance().error(msg)
#define LOG_DEBUG(msg) Logger::instance().debug(msg)

#endif // LOGGER_H
