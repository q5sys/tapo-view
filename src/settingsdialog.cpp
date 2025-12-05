#include "settingsdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QGroupBox>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , m_saveAllPathEdit(nullptr)
    , m_logPathEdit(nullptr)
    , m_applyButton(nullptr)
{
    setWindowTitle("Settings");
    setMinimumSize(550, 500);
    setupUI();
}

void SettingsDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    m_tabWidget = new QTabWidget(this);
    m_cameraWidgets.resize(4);
    
    // Global settings tab first
    QWidget *globalTab = createGlobalTab();
    m_tabWidget->addTab(globalTab, "Global Settings");
    
    // Camera tabs
    for (int i = 0; i < 4; ++i) {
        QWidget *tab = createCameraTab(i);
        m_tabWidget->addTab(tab, QString("Camera %1").arg(i + 1));
    }
    
    mainLayout->addWidget(m_tabWidget);
    
    // Dialog buttons with Apply
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    m_applyButton = new QPushButton("Apply", this);
    m_applyButton->setToolTip("Apply settings without closing the dialog");
    connect(m_applyButton, &QPushButton::clicked, this, &SettingsDialog::onApplyClicked);
    
    QPushButton *okButton = new QPushButton("OK", this);
    connect(okButton, &QPushButton::clicked, this, [this]() {
        emit settingsApplied();
        accept();
    });
    
    QPushButton *cancelButton = new QPushButton("Cancel", this);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_applyButton);
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);
    
    mainLayout->addLayout(buttonLayout);
}

QWidget* SettingsDialog::createGlobalTab()
{
    QWidget *tab = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(tab);
    
    // Save All Path
    QGroupBox *saveGroup = new QGroupBox("Combined Recording Settings", tab);
    QFormLayout *saveLayout = new QFormLayout(saveGroup);
    
    QHBoxLayout *saveAllLayout = new QHBoxLayout();
    m_saveAllPathEdit = new QLineEdit(tab);
    m_saveAllPathEdit->setPlaceholderText("Directory for combined recordings");
    saveAllLayout->addWidget(m_saveAllPathEdit);
    
    QPushButton *browseSaveAllBtn = new QPushButton("Browse...", tab);
    connect(browseSaveAllBtn, &QPushButton::clicked, this, &SettingsDialog::onBrowseSaveAllPath);
    saveAllLayout->addWidget(browseSaveAllBtn);
    
    saveLayout->addRow("Save All Path:", saveAllLayout);
    mainLayout->addWidget(saveGroup);
    
    // Log Path
    QGroupBox *logGroup = new QGroupBox("Logging Settings", tab);
    QFormLayout *logLayout = new QFormLayout(logGroup);
    
    QHBoxLayout *logPathLayout = new QHBoxLayout();
    m_logPathEdit = new QLineEdit(tab);
    m_logPathEdit->setPlaceholderText("Directory for log files");
    logPathLayout->addWidget(m_logPathEdit);
    
    QPushButton *browseLogBtn = new QPushButton("Browse...", tab);
    connect(browseLogBtn, &QPushButton::clicked, this, &SettingsDialog::onBrowseLogPath);
    logPathLayout->addWidget(browseLogBtn);
    
    logLayout->addRow("Log Path:", logPathLayout);
    
    QLabel *logNote = new QLabel("Log file: tapo-view.log will be created in this directory", tab);
    logNote->setStyleSheet("color: #666; font-size: 10px;");
    logLayout->addRow("", logNote);
    
    mainLayout->addWidget(logGroup);
    
    // Add stretch to push everything to top
    mainLayout->addStretch();
    
    return tab;
}

QWidget* SettingsDialog::createCameraTab(int index)
{
    QWidget *tab = new QWidget();
    QFormLayout *layout = new QFormLayout(tab);
    
    CameraConfigWidgets &widgets = m_cameraWidgets[index];
    
    widgets.nameEdit = new QLineEdit(tab);
    widgets.nameEdit->setPlaceholderText("e.g., East Camera");
    layout->addRow("Name:", widgets.nameEdit);
    
    widgets.urlEdit = new QLineEdit(tab);
    widgets.urlEdit->setPlaceholderText("e.g., rtsp://192.168.1.251/stream1");
    layout->addRow("RTSP URL:", widgets.urlEdit);
    
    widgets.usernameEdit = new QLineEdit(tab);
    widgets.usernameEdit->setPlaceholderText("e.g., admin");
    layout->addRow("Username:", widgets.usernameEdit);
    
    widgets.passwordEdit = new QLineEdit(tab);
    widgets.passwordEdit->setEchoMode(QLineEdit::Password);
    widgets.passwordEdit->setPlaceholderText("Enter password");
    layout->addRow("Password:", widgets.passwordEdit);
    
    QHBoxLayout *pathLayout = new QHBoxLayout();
    widgets.savePathEdit = new QLineEdit(tab);
    widgets.savePathEdit->setPlaceholderText("e.g., /mnt/recordings/camera1");
    pathLayout->addWidget(widgets.savePathEdit);
    
    QPushButton *browseBtn = new QPushButton("Browse...", tab);
    connect(browseBtn, &QPushButton::clicked, this, [this, index]() {
        onBrowseSavePath(index);
    });
    pathLayout->addWidget(browseBtn);
    
    layout->addRow("Save Path:", pathLayout);
    
    // Add note about URL format
    QLabel *urlNote = new QLabel("Note: URL should not include username/password - they will be added automatically", tab);
    urlNote->setStyleSheet("color: #666; font-size: 10px;");
    urlNote->setWordWrap(true);
    layout->addRow("", urlNote);
    
    return tab;
}

void SettingsDialog::onBrowseSavePath(int index)
{
    QString dir = QFileDialog::getExistingDirectory(this, 
        QString("Select Save Directory for Camera %1").arg(index + 1),
        m_cameraWidgets[index].savePathEdit->text());
    
    if (!dir.isEmpty()) {
        m_cameraWidgets[index].savePathEdit->setText(dir);
    }
}

void SettingsDialog::onBrowseSaveAllPath()
{
    QString dir = QFileDialog::getExistingDirectory(this, 
        "Select Directory for Combined Recordings",
        m_saveAllPathEdit->text());
    
    if (!dir.isEmpty()) {
        m_saveAllPathEdit->setText(dir);
    }
}

void SettingsDialog::onBrowseLogPath()
{
    QString dir = QFileDialog::getExistingDirectory(this, 
        "Select Directory for Log Files",
        m_logPathEdit->text());
    
    if (!dir.isEmpty()) {
        m_logPathEdit->setText(dir);
    }
}

void SettingsDialog::onApplyClicked()
{
    emit settingsApplied();
}

void SettingsDialog::setCameraConfigs(const QVector<CameraConfig> &configs)
{
    for (int i = 0; i < configs.size() && i < 4; ++i) {
        m_cameraWidgets[i].nameEdit->setText(configs[i].name);
        m_cameraWidgets[i].urlEdit->setText(configs[i].url);
        m_cameraWidgets[i].usernameEdit->setText(configs[i].username);
        m_cameraWidgets[i].passwordEdit->setText(configs[i].password);
        m_cameraWidgets[i].savePathEdit->setText(configs[i].savePath);
    }
}

QVector<CameraConfig> SettingsDialog::getCameraConfigs() const
{
    QVector<CameraConfig> configs;
    configs.resize(4);
    
    for (int i = 0; i < 4; ++i) {
        configs[i].name = m_cameraWidgets[i].nameEdit->text();
        configs[i].url = m_cameraWidgets[i].urlEdit->text();
        configs[i].username = m_cameraWidgets[i].usernameEdit->text();
        configs[i].password = m_cameraWidgets[i].passwordEdit->text();
        configs[i].savePath = m_cameraWidgets[i].savePathEdit->text();
    }
    
    return configs;
}

void SettingsDialog::setSaveAllPath(const QString &path)
{
    m_saveAllPathEdit->setText(path);
}

QString SettingsDialog::getSaveAllPath() const
{
    return m_saveAllPathEdit->text();
}

void SettingsDialog::setLogPath(const QString &path)
{
    m_logPathEdit->setText(path);
}

QString SettingsDialog::getLogPath() const
{
    return m_logPathEdit->text();
}

void SettingsDialog::setSingleCameraMode(bool single)
{
    if (single) {
        // In single camera mode, hide global settings and show only camera tab
        m_tabWidget->removeTab(0);  // Remove global settings tab
        
        // Remove extra camera tabs (keep only first one)
        while (m_tabWidget->count() > 1) {
            m_tabWidget->removeTab(1);
        }
        
        // Rename the tab
        m_tabWidget->setTabText(0, "Camera Settings");
    }
}
