#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QTabWidget>
#include <QPushButton>
#include <QVector>
#include "cameraconfig.h"

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);
    
    void setCameraConfigs(const QVector<CameraConfig> &configs);
    QVector<CameraConfig> getCameraConfigs() const;
    
    void setSaveAllPath(const QString &path);
    QString getSaveAllPath() const;
    
    void setLogPath(const QString &path);
    QString getLogPath() const;
    
    void setSingleCameraMode(bool single);

signals:
    void settingsApplied();

private slots:
    void onBrowseSavePath(int index);
    void onBrowseSaveAllPath();
    void onBrowseLogPath();
    void onApplyClicked();

private:
    struct CameraConfigWidgets {
        QLineEdit *nameEdit;
        QLineEdit *urlEdit;
        QLineEdit *usernameEdit;
        QLineEdit *passwordEdit;
        QLineEdit *savePathEdit;
    };
    
    QVector<CameraConfigWidgets> m_cameraWidgets;
    QTabWidget *m_tabWidget;
    
    // Global settings
    QLineEdit *m_saveAllPathEdit;
    QLineEdit *m_logPathEdit;
    
    QPushButton *m_applyButton;
    
    QWidget* createCameraTab(int index);
    QWidget* createGlobalTab();
    void setupUI();
};

#endif // SETTINGSDIALOG_H
