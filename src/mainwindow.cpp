#include "mainwindow.h"
#include "settingsdialog.h"
#include "logger.h"
#include <QMessageBox>
#include <QStatusBar>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QFrame>
#include <QTimer>

// CameraRow implementation
CameraRow::CameraRow(int index, QWidget *parent)
    : QWidget(parent)
    , m_index(index)
    , m_videoPane(nullptr)
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(10);
    
    // Name label
    m_nameLabel = new QLabel("Camera", this);
    m_nameLabel->setMinimumWidth(120);
    m_nameLabel->setStyleSheet("font-weight: bold;");
    layout->addWidget(m_nameLabel);
    
    // Status label
    m_statusLabel = new QLabel("Not Connected", this);
    m_statusLabel->setMinimumWidth(100);
    m_statusLabel->setStyleSheet("color: gray;");
    layout->addWidget(m_statusLabel);
    
    // Recording indicator
    m_recordingIndicator = new QLabel("", this);
    m_recordingIndicator->setMinimumWidth(80);
    layout->addWidget(m_recordingIndicator);
    
    layout->addStretch();
    
    // View button
    m_viewButton = new QPushButton("View", this);
    m_viewButton->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px 15px;");
    connect(m_viewButton, &QPushButton::clicked, this, [this]() {
        emit viewClicked(m_index);
    });
    layout->addWidget(m_viewButton);
    
    // Record button
    m_recordButton = new QPushButton("Record", this);
    m_recordButton->setStyleSheet("background-color: #2196F3; color: white; padding: 5px 15px;");
    connect(m_recordButton, &QPushButton::clicked, this, [this]() {
        emit recordClicked(m_index);
    });
    layout->addWidget(m_recordButton);
    
    // Edit button
    m_editButton = new QPushButton("Edit", this);
    m_editButton->setStyleSheet("background-color: #FF9800; color: white; padding: 5px 15px;");
    connect(m_editButton, &QPushButton::clicked, this, [this]() {
        emit editClicked(m_index);
    });
    layout->addWidget(m_editButton);
    
    // Remove button
    m_removeButton = new QPushButton("Remove", this);
    m_removeButton->setStyleSheet("background-color: #9E9E9E; color: white; padding: 5px 15px;");
    connect(m_removeButton, &QPushButton::clicked, this, [this]() {
        emit removeClicked(m_index);
    });
    layout->addWidget(m_removeButton);
    
    // Add a separator line at the bottom
    setStyleSheet("CameraRow { border-bottom: 1px solid #ccc; }");
}

void CameraRow::setConfig(const CameraConfig &config)
{
    m_config = config;
    QString name = config.name.isEmpty() ? QString("Camera %1").arg(m_index + 1) : config.name;
    m_nameLabel->setText(name);
}

CameraConfig CameraRow::getConfig() const
{
    return m_config;
}

void CameraRow::setVideoPane(VideoPane *pane)
{
    m_videoPane = pane;
}

void CameraRow::setIndex(int index)
{
    m_index = index;
    if (m_config.name.isEmpty()) {
        m_nameLabel->setText(QString("Camera %1").arg(index + 1));
    }
}

void CameraRow::updateStatus(const QString &status, const QString &color)
{
    m_statusLabel->setText(status);
    m_statusLabel->setStyleSheet(QString("color: %1;").arg(color));
}

void CameraRow::setRecording(bool recording)
{
    if (recording) {
        m_recordingIndicator->setText("🔴 Recording");
        m_recordingIndicator->setStyleSheet("color: red; font-weight: bold;");
        m_recordButton->setText("Stop Rec");
        m_recordButton->setStyleSheet("background-color: #f44336; color: white; padding: 5px 15px;");
    } else {
        m_recordingIndicator->setText("");
        m_recordButton->setText("Record");
        m_recordButton->setStyleSheet("background-color: #2196F3; color: white; padding: 5px 15px;");
    }
}

void CameraRow::setConnected(bool connected)
{
    if (connected) {
        m_viewButton->setText("Disconnect");
        m_viewButton->setStyleSheet("background-color: #f44336; color: white; padding: 5px 15px;");
        updateStatus("Connected", "green");
    } else {
        m_viewButton->setText("View");
        m_viewButton->setStyleSheet("background-color: #4CAF50; color: white; padding: 5px 15px;");
        updateStatus("Not Connected", "gray");
    }
}

// MainWindow implementation
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_recordingManager(nullptr)
    , m_configManager(nullptr)
    , m_cameraListWidget(nullptr)
    , m_cameraListLayout(nullptr)
    , m_scrollArea(nullptr)
    , m_recordAllButton(nullptr)
    , m_isRecordingAll(false)
{
    setWindowTitle("Tapo View - Control Panel");
    setMinimumSize(700, 400);
    resize(750, 500);
    
    m_configManager = new ConfigManager(this);
    m_recordingManager = new RecordingManager(this);
    
    // Connect recording signals
    connect(m_recordingManager, &RecordingManager::recordingStarted, this, &MainWindow::onRecordingStarted);
    connect(m_recordingManager, &RecordingManager::recordingStopped, this, &MainWindow::onRecordingStopped);
    
    setupUI();
    loadConfiguration();
    
    LOG_INFO("Application started");
}

MainWindow::~MainWindow()
{
    LOG_INFO("Application shutting down");
    
    // Stop all recordings and streams
    for (int i = 0; i < m_videoPanes.size(); i++) {
        m_recordingManager->stopRecording(i);
        if (m_videoPanes[i]) {
            m_videoPanes[i]->stopStream();
        }
    }
    
    LOG_INFO("Application closing");
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    // Title
    QLabel *titleLabel = new QLabel("Tapo Camera Control Panel", this);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // Global controls
    QHBoxLayout *globalControls = new QHBoxLayout();
    
    QPushButton *viewAllBtn = new QPushButton("View All", this);
    viewAllBtn->setStyleSheet("background-color: #4CAF50; color: white; padding: 8px 16px; font-weight: bold;");
    connect(viewAllBtn, &QPushButton::clicked, this, &MainWindow::viewAll);
    globalControls->addWidget(viewAllBtn);
    
    QPushButton *disconnectAllBtn = new QPushButton("Disconnect All", this);
    disconnectAllBtn->setStyleSheet("background-color: #f44336; color: white; padding: 8px 16px; font-weight: bold;");
    connect(disconnectAllBtn, &QPushButton::clicked, this, &MainWindow::disconnectAll);
    globalControls->addWidget(disconnectAllBtn);
    
    m_recordAllButton = new QPushButton("Record All", this);
    m_recordAllButton->setStyleSheet("background-color: #2196F3; color: white; padding: 8px 16px; font-weight: bold;");
    connect(m_recordAllButton, &QPushButton::clicked, this, &MainWindow::toggleRecordAll);
    globalControls->addWidget(m_recordAllButton);
    
    globalControls->addStretch();
    
    QPushButton *addCameraBtn = new QPushButton("+ Add Camera", this);
    addCameraBtn->setStyleSheet("background-color: #9C27B0; color: white; padding: 8px 16px; font-weight: bold;");
    connect(addCameraBtn, &QPushButton::clicked, this, &MainWindow::addCamera);
    globalControls->addWidget(addCameraBtn);
    
    mainLayout->addLayout(globalControls);
    
    // Camera list header
    QWidget *headerWidget = new QWidget(this);
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(5, 5, 5, 5);
    
    QLabel *hName = new QLabel("Camera Name", this);
    hName->setMinimumWidth(120);
    hName->setStyleSheet("font-weight: bold; color: #666;");
    headerLayout->addWidget(hName);
    
    QLabel *hStatus = new QLabel("Status", this);
    hStatus->setMinimumWidth(100);
    hStatus->setStyleSheet("font-weight: bold; color: #666;");
    headerLayout->addWidget(hStatus);
    
    QLabel *hRec = new QLabel("Recording", this);
    hRec->setMinimumWidth(80);
    hRec->setStyleSheet("font-weight: bold; color: #666;");
    headerLayout->addWidget(hRec);
    
    headerLayout->addStretch();
    
    QLabel *hActions = new QLabel("Actions", this);
    hActions->setStyleSheet("font-weight: bold; color: #666;");
    headerLayout->addWidget(hActions);
    
    // Padding for buttons
    QLabel *spacer = new QLabel("", this);
    spacer->setMinimumWidth(350);
    headerLayout->addWidget(spacer);
    
    mainLayout->addWidget(headerWidget);
    
    // Scroll area for camera list
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    
    m_cameraListWidget = new QWidget(this);
    m_cameraListLayout = new QVBoxLayout(m_cameraListWidget);
    m_cameraListLayout->setSpacing(2);
    m_cameraListLayout->setContentsMargins(0, 0, 0, 0);
    m_cameraListLayout->addStretch();
    
    m_scrollArea->setWidget(m_cameraListWidget);
    mainLayout->addWidget(m_scrollArea);
    
    // Status bar
    statusBar()->showMessage("Ready - Add cameras using the '+ Add Camera' button");
}

void MainWindow::loadConfiguration()
{
    // Load all cameras from config
    int cameraCount = m_configManager->getCameraCount();
    
    for (int i = 0; i < cameraCount; i++) {
        CameraConfig config = m_configManager->getCamera(i);
        if (config.isValid() || !config.name.isEmpty()) {
            CameraRow *row = createCameraRow(i, config);
            
            // Insert before the stretch
            m_cameraListLayout->insertWidget(m_cameraListLayout->count() - 1, row);
            m_cameraRows.append(row);
        }
    }
    
    if (m_cameraRows.isEmpty()) {
        statusBar()->showMessage("No cameras configured - Add cameras using the '+ Add Camera' button");
    } else {
        statusBar()->showMessage(QString("%1 camera(s) loaded").arg(m_cameraRows.size()));
    }
}

void MainWindow::saveConfiguration()
{
    // Clear existing cameras in config
    m_configManager->clearCameras();
    
    // Save all camera configs
    for (int i = 0; i < m_cameraRows.size(); i++) {
        m_configManager->setCamera(i, m_cameraRows[i]->getConfig());
    }
    
    m_configManager->saveConfig();
}

CameraRow *MainWindow::createCameraRow(int index, const CameraConfig &config)
{
    CameraRow *row = new CameraRow(index, this);
    row->setConfig(config);
    
    // Create video pane for this camera
    VideoPane *pane = new VideoPane(index, this);
    pane->setConfig(config);
    
    connect(pane, &VideoPane::streamConnected, this, &MainWindow::onStreamConnected);
    connect(pane, &VideoPane::streamDisconnected, this, &MainWindow::onStreamDisconnected);
    connect(pane, &VideoPane::streamError, this, &MainWindow::onStreamError);
    
    row->setVideoPane(pane);
    m_videoPanes.append(pane);
    
    // Connect row signals
    connect(row, &CameraRow::viewClicked, this, &MainWindow::onViewClicked);
    connect(row, &CameraRow::recordClicked, this, &MainWindow::onRecordClicked);
    connect(row, &CameraRow::removeClicked, this, &MainWindow::onRemoveClicked);
    connect(row, &CameraRow::editClicked, this, &MainWindow::onEditClicked);
    
    return row;
}

void MainWindow::updateIndices()
{
    for (int i = 0; i < m_cameraRows.size(); i++) {
        m_cameraRows[i]->setIndex(i);
        if (m_videoPanes[i]) {
            m_videoPanes[i]->setIndex(i);
        }
    }
}

void MainWindow::viewAll()
{
    LOG_INFO("Viewing all cameras...");
    statusBar()->showMessage("Opening all camera views...");
    
    for (int i = 0; i < m_cameraRows.size(); i++) {
        VideoPane *pane = m_cameraRows[i]->getVideoPane();
        if (pane && !pane->isStreaming() && m_cameraRows[i]->getConfig().isValid()) {
            pane->startStream();
        }
    }
}

void MainWindow::disconnectAll()
{
    LOG_INFO("Disconnecting all cameras");
    statusBar()->showMessage("Disconnecting all cameras...");
    
    for (int i = 0; i < m_cameraRows.size(); i++) {
        VideoPane *pane = m_cameraRows[i]->getVideoPane();
        if (pane) {
            pane->stopStream();
        }
    }
}

void MainWindow::toggleRecordAll()
{
    m_isRecordingAll = !m_isRecordingAll;
    
    if (m_isRecordingAll) {
        LOG_INFO("Starting recording on all cameras");
        m_recordAllButton->setText("Stop All Rec");
        m_recordAllButton->setStyleSheet("background-color: #f44336; color: white; padding: 8px 16px; font-weight: bold;");
        
        for (int i = 0; i < m_cameraRows.size(); i++) {
            if (!m_recordingManager->isRecording(i)) {
                CameraConfig config = m_cameraRows[i]->getConfig();
                if (config.isValid()) {
                    m_recordingManager->startRecording(i, config);
                }
            }
        }
    } else {
        LOG_INFO("Stopping recording on all cameras");
        m_recordAllButton->setText("Record All");
        m_recordAllButton->setStyleSheet("background-color: #2196F3; color: white; padding: 8px 16px; font-weight: bold;");
        
        for (int i = 0; i < m_cameraRows.size(); i++) {
            if (m_recordingManager->isRecording(i)) {
                m_recordingManager->stopRecording(i);
            }
        }
    }
}

void MainWindow::addCamera()
{
    // Create a new camera with default config
    CameraConfig config;
    config.name = QString("Camera %1").arg(m_cameraRows.size() + 1);
    
    int newIndex = m_cameraRows.size();
    CameraRow *row = createCameraRow(newIndex, config);
    
    // Insert before the stretch
    m_cameraListLayout->insertWidget(m_cameraListLayout->count() - 1, row);
    m_cameraRows.append(row);
    
    saveConfiguration();
    
    statusBar()->showMessage(QString("Added %1 - Click 'Edit' to configure").arg(config.name), 3000);
    
    // Open edit dialog immediately
    onEditClicked(newIndex);
}

void MainWindow::onViewClicked(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    VideoPane *pane = m_cameraRows[index]->getVideoPane();
    if (!pane) return;
    
    if (pane->isStreaming()) {
        pane->stopStream();
    } else {
        CameraConfig config = m_cameraRows[index]->getConfig();
        if (config.isValid()) {
            pane->startStream();
        } else {
            QMessageBox::warning(this, "View Error", 
                "Camera is not properly configured. Click 'Edit' to configure.");
        }
    }
}

void MainWindow::onRecordClicked(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    if (m_recordingManager->isRecording(index)) {
        m_recordingManager->stopRecording(index);
    } else {
        CameraConfig config = m_cameraRows[index]->getConfig();
        if (config.isValid()) {
            m_recordingManager->startRecording(index, config);
        } else {
            QMessageBox::warning(this, "Recording Error", 
                "Camera is not properly configured. Click 'Edit' to configure.");
        }
    }
}

void MainWindow::onRemoveClicked(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    QString name = m_cameraRows[index]->getConfig().name;
    if (name.isEmpty()) name = QString("Camera %1").arg(index + 1);
    
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Remove Camera",
        QString("Are you sure you want to remove '%1'?").arg(name),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        // Stop recording and streaming
        m_recordingManager->stopRecording(index);
        VideoPane *pane = m_cameraRows[index]->getVideoPane();
        if (pane) {
            pane->stopStream();
            m_videoPanes.removeAt(index);
            delete pane;
        }
        
        // Remove the row
        CameraRow *row = m_cameraRows[index];
        m_cameraListLayout->removeWidget(row);
        m_cameraRows.removeAt(index);
        delete row;
        
        // Update indices
        updateIndices();
        
        saveConfiguration();
        
        statusBar()->showMessage(QString("Removed %1").arg(name), 3000);
    }
}

void MainWindow::onEditClicked(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    CameraConfig config = m_cameraRows[index]->getConfig();
    
    // Simple edit dialog
    SettingsDialog dialog(this);
    dialog.setWindowTitle(QString("Edit Camera %1").arg(index + 1));
    
    QVector<CameraConfig> configs;
    configs.append(config);
    dialog.setCameraConfigs(configs);
    dialog.setSaveAllPath(m_configManager->getSaveAllPath());
    dialog.setLogPath(m_configManager->getLogPath());
    dialog.setSingleCameraMode(true);
    
    if (dialog.exec() == QDialog::Accepted) {
        QVector<CameraConfig> newConfigs = dialog.getCameraConfigs();
        if (!newConfigs.isEmpty()) {
            CameraConfig newConfig = newConfigs[0];
            m_cameraRows[index]->setConfig(newConfig);
            
            VideoPane *pane = m_cameraRows[index]->getVideoPane();
            if (pane) {
                pane->setConfig(newConfig);
            }
            
            saveConfiguration();
            statusBar()->showMessage("Camera settings saved", 3000);
        }
    }
}

void MainWindow::onStreamConnected(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    m_cameraRows[index]->setConnected(true);
    QString name = m_cameraRows[index]->getConfig().name;
    statusBar()->showMessage(QString("%1 connected").arg(name), 3000);
}

void MainWindow::onStreamDisconnected(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    m_cameraRows[index]->setConnected(false);
    QString name = m_cameraRows[index]->getConfig().name;
    statusBar()->showMessage(QString("%1 disconnected").arg(name), 3000);
}

void MainWindow::onStreamError(int index, const QString &error)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    m_cameraRows[index]->setConnected(false);
    m_cameraRows[index]->updateStatus("Error", "red");
    QString name = m_cameraRows[index]->getConfig().name;
    statusBar()->showMessage(QString("Error on %1: %2").arg(name).arg(error), 5000);
}

void MainWindow::onRecordingStarted(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    m_cameraRows[index]->setRecording(true);
}

void MainWindow::onRecordingStopped(int index)
{
    if (index < 0 || index >= m_cameraRows.size()) return;
    
    m_cameraRows[index]->setRecording(false);
}
