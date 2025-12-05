#include "recordingmanager.h"
#include "logger.h"
#include <QDir>

// 1 hour in milliseconds
static const int SEGMENT_DURATION_MS = 60 * 60 * 1000;

RecordingManager::RecordingManager(QObject *parent)
    : QObject(parent)
    , m_combinedProcess(nullptr)
    , m_combinedTimer(nullptr)
{
}

RecordingManager::~RecordingManager()
{
    stopRecordingAll();
    stopCombinedRecording();
}

QString RecordingManager::generateFilename(const CameraConfig &config, const QDateTime &time) const
{
    // Format: year-month-day-hour-minute-username
    // Use TS (MPEG Transport Stream) - handles bad timestamps from Tapo cameras
    QString filename = time.toString("yyyy-MM-dd-HH-mm") + "-" + config.username + ".ts";
    return config.savePath + "/" + filename;
}

QString RecordingManager::generateCombinedFilename(const QDateTime &time) const
{
    QString filename = time.toString("yyyy-MM-dd-HH-mm") + "-combined.mp4";
    return m_combinedSavePath + "/" + filename;
}

void RecordingManager::startRecording(int cameraIndex, const CameraConfig &config)
{
    if (m_recordings.contains(cameraIndex)) {
        stopRecording(cameraIndex);
    }
    
    // Ensure save directory exists
    QDir dir(config.savePath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    RecordingSession session;
    session.config = config;
    session.startTime = QDateTime::currentDateTime();
    session.process = new QProcess(this);
    session.segmentTimer = new QTimer(this);
    
    connect(session.segmentTimer, &QTimer::timeout, this, &RecordingManager::onRecordingSegmentTimer);
    session.segmentTimer->setProperty("cameraIndex", cameraIndex);
    
    m_recordings[cameraIndex] = session;
    startRecordingProcess(cameraIndex);
    
    emit recordingStarted(cameraIndex);
}

void RecordingManager::startRecordingProcess(int cameraIndex)
{
    if (!m_recordings.contains(cameraIndex)) {
        return;
    }
    
    RecordingSession &session = m_recordings[cameraIndex];
    
    // Stop existing process if any
    if (session.process->state() != QProcess::NotRunning) {
        session.process->terminate();
        session.process->waitForFinished(2000);
    }
    
    session.startTime = QDateTime::currentDateTime();
    QString outputFile = generateFilename(session.config, session.startTime);
    QString authUrl = session.config.getAuthenticatedUrl();
    
    // Use mpv for recording - it handles Tapo digest auth properly
    // stream-record dumps the raw stream while the demuxer processes it
    // Must NOT use --vid=no or --aid=no as that prevents recording
    QStringList args;
    args << "--demuxer-lavf-o=rtsp_transport=tcp"
         << "--stream-record=" + outputFile
         << "--no-osc"
         << "--no-terminal"
         << authUrl;
    
    LOG_INFO(QString("Starting recording for Camera %1 to %2").arg(cameraIndex + 1).arg(outputFile));
    LOG_DEBUG(QString("mpv command: mpv %1").arg(args.join(" ")));
    
    // Disconnect any existing connections to prevent duplicates
    disconnect(session.process, nullptr, this, nullptr);
    
    connect(session.process, &QProcess::errorOccurred, this, &RecordingManager::onProcessError);
    connect(session.process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &RecordingManager::onProcessFinished);
    connect(session.process, &QProcess::readyReadStandardOutput, this, [this, cameraIndex]() {
        if (m_recordings.contains(cameraIndex)) {
            QByteArray out = m_recordings[cameraIndex].process->readAllStandardOutput();
            if (!out.isEmpty()) {
                QString outStr = QString::fromUtf8(out).trimmed();
                if (outStr.contains("error", Qt::CaseInsensitive) || outStr.contains("fail", Qt::CaseInsensitive)) {
                    LOG_WARNING(QString("Camera %1 ffmpeg: %2").arg(cameraIndex + 1).arg(outStr.left(200)));
                }
            }
        }
    });
    
    session.process->setProperty("cameraIndex", cameraIndex);
    session.process->setProcessChannelMode(QProcess::MergedChannels);
    session.process->start("mpv", args);
    
    if (!session.process->waitForStarted(5000)) {
        LOG_ERROR(QString("Camera %1: mpv recording failed to start").arg(cameraIndex + 1));
    } else {
        LOG_DEBUG(QString("Camera %1: mpv recording started successfully").arg(cameraIndex + 1));
    }
    
    // Set timer for 1 hour segment
    session.segmentTimer->start(SEGMENT_DURATION_MS);
}

void RecordingManager::stopRecording(int cameraIndex)
{
    if (!m_recordings.contains(cameraIndex)) {
        return;
    }
    
    RecordingSession &session = m_recordings[cameraIndex];
    
    session.segmentTimer->stop();
    delete session.segmentTimer;
    
    if (session.process->state() != QProcess::NotRunning) {
        // Send 'q' to ffmpeg for graceful shutdown
        session.process->write("q");
        session.process->waitForFinished(3000);
        if (session.process->state() != QProcess::NotRunning) {
            session.process->terminate();
            session.process->waitForFinished(2000);
            if (session.process->state() != QProcess::NotRunning) {
                session.process->kill();
            }
        }
    }
    
    delete session.process;
    m_recordings.remove(cameraIndex);
    
    emit recordingStopped(cameraIndex);
}

bool RecordingManager::isRecording(int cameraIndex) const
{
    return m_recordings.contains(cameraIndex);
}

void RecordingManager::startRecordingAll(const QVector<CameraConfig> &configs)
{
    for (int i = 0; i < configs.size() && i < 4; ++i) {
        if (configs[i].isValid()) {
            startRecording(i, configs[i]);
        }
    }
}

void RecordingManager::stopRecordingAll()
{
    QList<int> indices = m_recordings.keys();
    for (int index : indices) {
        stopRecording(index);
    }
}

void RecordingManager::startCombinedRecording(const QVector<CameraConfig> &configs, const QString &savePath)
{
    if (m_combinedProcess) {
        stopCombinedRecording();
    }
    
    m_combinedConfigs = configs;
    m_combinedSavePath = savePath;
    
    // Ensure save directory exists
    QDir dir(savePath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    m_combinedProcess = new QProcess(this);
    m_combinedTimer = new QTimer(this);
    connect(m_combinedTimer, &QTimer::timeout, this, &RecordingManager::onCombinedSegmentTimer);
    
    startCombinedProcess();
    
    emit combinedRecordingStarted();
}

void RecordingManager::startCombinedProcess()
{
    if (!m_combinedProcess) {
        return;
    }
    
    if (m_combinedProcess->state() != QProcess::NotRunning) {
        m_combinedProcess->terminate();
        m_combinedProcess->waitForFinished(2000);
    }
    
    m_combinedStartTime = QDateTime::currentDateTime();
    QString outputFile = generateCombinedFilename(m_combinedStartTime);
    
    // Build ffmpeg command for 2x2 grid
    QStringList args;
    args << "-rtsp_transport" << "tcp";
    
    // Add all inputs
    for (const CameraConfig &config : m_combinedConfigs) {
        if (config.isValid()) {
            args << "-i" << config.getAuthenticatedUrl();
        }
    }
    
    // Create 2x2 grid filter
    args << "-filter_complex"
         << "[0:v]scale=640:480[v0];"
            "[1:v]scale=640:480[v1];"
            "[2:v]scale=640:480[v2];"
            "[3:v]scale=640:480[v3];"
            "[v0][v1]hstack[top];"
            "[v2][v3]hstack[bottom];"
            "[top][bottom]vstack[out]"
         << "-map" << "[out]"
         << "-c:v" << "libx264"
         << "-preset" << "fast"
         << "-crf" << "23"
         << "-f" << "mp4"
         << "-y"
         << outputFile;
    
    LOG_INFO(QString("Starting combined recording to %1").arg(outputFile));
    
    m_combinedProcess->start("ffmpeg", args);
    m_combinedTimer->start(SEGMENT_DURATION_MS);
}

void RecordingManager::stopCombinedRecording()
{
    if (!m_combinedProcess) {
        return;
    }
    
    if (m_combinedTimer) {
        m_combinedTimer->stop();
        delete m_combinedTimer;
        m_combinedTimer = nullptr;
    }
    
    if (m_combinedProcess->state() != QProcess::NotRunning) {
        m_combinedProcess->write("q");
        m_combinedProcess->waitForFinished(3000);
        if (m_combinedProcess->state() != QProcess::NotRunning) {
            m_combinedProcess->terminate();
            m_combinedProcess->waitForFinished(2000);
            if (m_combinedProcess->state() != QProcess::NotRunning) {
                m_combinedProcess->kill();
            }
        }
    }
    
    delete m_combinedProcess;
    m_combinedProcess = nullptr;
    m_combinedConfigs.clear();
    
    emit combinedRecordingStopped();
}

bool RecordingManager::isCombinedRecording() const
{
    return m_combinedProcess != nullptr && m_combinedProcess->state() != QProcess::NotRunning;
}

void RecordingManager::onRecordingSegmentTimer()
{
    QTimer *timer = qobject_cast<QTimer*>(sender());
    if (!timer) return;
    
    int cameraIndex = timer->property("cameraIndex").toInt();
    if (m_recordings.contains(cameraIndex)) {
        LOG_INFO(QString("1-hour segment timer triggered for Camera %1 - starting new recording").arg(cameraIndex + 1));
        startRecordingProcess(cameraIndex);
    }
}

void RecordingManager::onCombinedSegmentTimer()
{
    LOG_INFO("1-hour segment timer triggered for combined recording - starting new recording");
    startCombinedProcess();
}

void RecordingManager::onProcessError(QProcess::ProcessError error)
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (!process) return;
    
    int cameraIndex = process->property("cameraIndex").toInt();
    LOG_ERROR(QString("Recording process error for Camera %1: %2").arg(cameraIndex + 1).arg(static_cast<int>(error)));
    emit recordingError(cameraIndex, QString("Process error: %1").arg(error));
}

void RecordingManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Q_UNUSED(exitCode);
    Q_UNUSED(exitStatus);
    
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (!process) return;
    
    int cameraIndex = process->property("cameraIndex").toInt();
    LOG_INFO(QString("Recording process finished for Camera %1").arg(cameraIndex + 1));
}
