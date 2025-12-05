#include "videopane.h"
#include "logger.h"
#include <clocale>

VideoPane::VideoPane(int index, QObject *parent)
    : QObject(parent)
    , m_index(index)
    , m_process(nullptr)
    , m_isStreaming(false)
    , m_isConnected(false)
{
}

VideoPane::~VideoPane()
{
    stopStream();
}

void VideoPane::setConfig(const CameraConfig &config)
{
    m_config = config;
}

CameraConfig VideoPane::getConfig() const
{
    return m_config;
}

QString VideoPane::getCameraName() const
{
    return m_config.name.isEmpty() ? QString("Camera %1").arg(m_index + 1) : m_config.name;
}

QString VideoPane::urlEncode(const QString &str) const
{
    QString encoded;
    for (const QChar &c : str) {
        if (c.isLetterOrNumber() || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += c;
        } else {
            encoded += QStringLiteral("%") + QString::number(c.toLatin1(), 16).toUpper().rightJustified(2, '0');
        }
    }
    return encoded;
}

void VideoPane::startStream()
{
    if (!m_config.isValid()) {
        LOG_ERROR(QString("Camera %1: Invalid configuration").arg(m_index + 1));
        emit streamError(m_index, "Invalid configuration");
        return;
    }
    
    stopStream();
    
    LOG_INFO(QString("Camera %1: Starting stream from %2").arg(m_index + 1).arg(m_config.url));
    
    // Build authenticated URL
    QString authUrl = m_config.url;
    if (authUrl.startsWith("rtsp://")) {
        QString encodedUser = urlEncode(m_config.username);
        QString encodedPass = urlEncode(m_config.password);
        authUrl.insert(7, encodedUser + ":" + encodedPass + "@");
    }
    
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    
    connect(m_process, &QProcess::started, this, &VideoPane::onProcessStarted);
    connect(m_process, &QProcess::errorOccurred, this, &VideoPane::onProcessError);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &VideoPane::onProcessFinished);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &VideoPane::onProcessReadyRead);
    
    // Calculate window position based on index (2x2 grid)
    int screenWidth = 1920;  // Assume 1920x1080 screen
    int screenHeight = 1080;
    int windowWidth = screenWidth / 2 - 20;
    int windowHeight = screenHeight / 2 - 50;
    int x = (m_index % 2) * (windowWidth + 10) + 10;
    int y = (m_index / 2) * (windowHeight + 40) + 30;
    
    QString geometry = QString("%1x%2+%3+%4").arg(windowWidth).arg(windowHeight).arg(x).arg(y);
    QString windowTitle = getCameraName();
    
    // mpv arguments for a nice movable window
    QStringList args;
    args << QString("--geometry=%1").arg(geometry)
         << QString("--title=%1").arg(windowTitle)
         << "--profile=low-latency"
         << "--hwdec=auto"
         << "--audio=no"
         << "--demuxer-lavf-o=rtsp_transport=tcp"
         << "--osc=no"
         << "--osd-level=1"
         << "--osd-font-size=24"
         << QString("--osd-playing-msg=%1").arg(windowTitle)
         << "--keep-open=no"
         << "--force-window=yes"
         << authUrl;
    
    // Set C locale for mpv
    std::setlocale(LC_NUMERIC, "C");
    
    LOG_DEBUG(QString("Camera %1: Starting mpv with title '%2'").arg(m_index + 1).arg(windowTitle));
    m_process->start("mpv", args);
    m_isStreaming = true;
}

void VideoPane::stopStream()
{
    if (m_process) {
        if (m_process->state() != QProcess::NotRunning) {
            m_process->terminate();
            if (!m_process->waitForFinished(2000)) {
                m_process->kill();
                m_process->waitForFinished(1000);
            }
        }
        delete m_process;
        m_process = nullptr;
    }
    
    m_isStreaming = false;
    m_isConnected = false;
    
    LOG_INFO(QString("Camera %1: Stream stopped").arg(m_index + 1));
}

bool VideoPane::isStreaming() const
{
    return m_isStreaming && m_process && m_process->state() == QProcess::Running;
}

void VideoPane::onProcessStarted()
{
    LOG_INFO(QString("Camera %1: mpv process started").arg(m_index + 1));
    m_isConnected = true;
    
    // Give mpv a moment to connect, then signal connected
    QTimer::singleShot(2000, this, [this]() {
        if (m_process && m_process->state() == QProcess::Running) {
            emit streamConnected(m_index);
        }
    });
}

void VideoPane::onProcessError(QProcess::ProcessError error)
{
    QString errorMsg;
    switch (error) {
        case QProcess::FailedToStart:
            errorMsg = "mpv failed to start - is mpv installed?";
            break;
        case QProcess::Crashed:
            errorMsg = "mpv crashed";
            break;
        default:
            errorMsg = QString("mpv error: %1").arg(error);
            break;
    }
    
    LOG_ERROR(QString("Camera %1: %2").arg(m_index + 1).arg(errorMsg));
    m_isStreaming = false;
    m_isConnected = false;
    emit streamError(m_index, errorMsg);
}

void VideoPane::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    QString status = (exitStatus == QProcess::NormalExit && exitCode == 0) ? "Stream ended" : "Stream error";
    LOG_INFO(QString("Camera %1: %2 (exit code: %3)").arg(m_index + 1).arg(status).arg(exitCode));
    
    m_isStreaming = false;
    m_isConnected = false;
    emit streamDisconnected(m_index);
}

void VideoPane::onProcessReadyRead()
{
    if (!m_process) return;
    
    QByteArray output = m_process->readAll();
    if (!output.isEmpty()) {
        QString outStr = QString::fromUtf8(output).trimmed();
        if (!outStr.isEmpty() && outStr.contains("error", Qt::CaseInsensitive)) {
            LOG_WARNING(QString("Camera %1: %2").arg(m_index + 1).arg(outStr));
        }
    }
}
