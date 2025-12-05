#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QToolBar>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QVector>
#include "videopane.h"
#include "configmanager.h"
#include "recordingmanager.h"

// Widget to represent a single camera row in the list
class CameraRow : public QWidget
{
    Q_OBJECT

public:
    explicit CameraRow(int index, QWidget *parent = nullptr);
    
    void setConfig(const CameraConfig &config);
    CameraConfig getConfig() const;
    void setVideoPane(VideoPane *pane);
    VideoPane *getVideoPane() const { return m_videoPane; }
    int getIndex() const { return m_index; }
    void setIndex(int index);
    
    void updateStatus(const QString &status, const QString &color);
    void setRecording(bool recording);
    void setConnected(bool connected);

signals:
    void viewClicked(int index);
    void recordClicked(int index);
    void removeClicked(int index);
    void editClicked(int index);

private:
    int m_index;
    VideoPane *m_videoPane;
    CameraConfig m_config;
    
    QLabel *m_nameLabel;
    QLabel *m_statusLabel;
    QLabel *m_recordingIndicator;
    QPushButton *m_viewButton;
    QPushButton *m_recordButton;
    QPushButton *m_editButton;
    QPushButton *m_removeButton;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void viewAll();
    void disconnectAll();
    void toggleRecordAll();
    void addCamera();
    void onViewClicked(int index);
    void onRecordClicked(int index);
    void onRemoveClicked(int index);
    void onEditClicked(int index);
    void onStreamConnected(int index);
    void onStreamDisconnected(int index);
    void onStreamError(int index, const QString &error);
    void onRecordingStarted(int index);
    void onRecordingStopped(int index);

private:
    void setupUI();
    void loadConfiguration();
    void saveConfiguration();
    CameraRow *createCameraRow(int index, const CameraConfig &config);
    void updateIndices();
    
    QVector<CameraRow*> m_cameraRows;
    QVector<VideoPane*> m_videoPanes;
    RecordingManager *m_recordingManager;
    ConfigManager *m_configManager;
    
    // UI elements
    QWidget *m_cameraListWidget;
    QVBoxLayout *m_cameraListLayout;
    QScrollArea *m_scrollArea;
    QPushButton *m_recordAllButton;
    bool m_isRecordingAll;
};

#endif // MAINWINDOW_H
