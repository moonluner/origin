#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QAction>
#include <QMenuBar>
#include <QToolBar>
#include <QMessageBox>

class VideoWidget;
class PlayerController;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onOpenFile();
    void onPlayPause();
    void onStop();
    void onSeek(int value);
    void onDurationChanged(int ms);
    void onPositionChanged(int ms);
    void onPlaybackFinished();
    void onError(QString msg);

private:
    void setupUI();
    void updateButtons();
    QString formatTime(int ms) const;

    VideoWidget* videoWidget;
    PlayerController* controller;

    QPushButton* playPauseBtn;
    QPushButton* stopBtn;
    QSlider* progressSlider;
    QLabel* timeLabel;

    QAction* openAction;

    int m_duration = 0;
    bool m_isSeeking = false;
};

#endif // MAINWINDOW_H
