#include "mainwindow.h"
#include "videowidget.h"
#include "playercontroller.h"
#include <QFileDialog>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), controller(new PlayerController(this))
{
    setupUI();
    setMinimumSize(640, 480);
    resize(800, 600);

    controller->setVideoWidget(videoWidget);

    connect(controller, &PlayerController::durationChanged, this, &MainWindow::onDurationChanged);
    connect(controller, &PlayerController::positionChanged, this, &MainWindow::onPositionChanged);
    connect(controller, &PlayerController::playbackFinished, this, &MainWindow::onPlaybackFinished);
    connect(controller, &PlayerController::error, this, &MainWindow::onError);
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    // 菜单栏
    QMenu* fileMenu = menuBar()->addMenu("文件(&F)");
    openAction = new QAction("打开(&O)...", this);
    openAction->setShortcut(QKeySequence::Open);
    fileMenu->addAction(openAction);
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenFile);

    // 视频控件
    videoWidget = new VideoWidget(this);

    // 控制栏
    playPauseBtn = new QPushButton("▶ 播放", this);
    stopBtn = new QPushButton("■ 停止", this);
    stopBtn->setEnabled(false);
    progressSlider = new QSlider(Qt::Horizontal, this);
    progressSlider->setRange(0, 0);
    timeLabel = new QLabel("00:00 / 00:00", this);
    timeLabel->setMinimumWidth(120);

    QHBoxLayout* controlLayout = new QHBoxLayout;
    controlLayout->addWidget(playPauseBtn);
    controlLayout->addWidget(stopBtn);
    controlLayout->addWidget(progressSlider, 1);
    controlLayout->addWidget(timeLabel);

    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->addWidget(videoWidget, 1);
    mainLayout->addLayout(controlLayout);

    setCentralWidget(centralWidget);

    connect(playPauseBtn, &QPushButton::clicked, this, &MainWindow::onPlayPause);
    connect(stopBtn, &QPushButton::clicked, this, &MainWindow::onStop);
    connect(progressSlider, &QSlider::sliderMoved, this, &MainWindow::onSeek);
}

void MainWindow::onOpenFile()
{
    QString path = QFileDialog::getOpenFileName(this,
        "选择视频文件", "",
        "视频文件 (*.mp4 *.mkv *.avi *.flv *.wmv *.mov *.webm);;所有文件 (*.*)");
    if (path.isEmpty()) return;

    controller->openFile(path);
    setWindowTitle("HelloQtCMake Player - " + QFileInfo(path).fileName());

    onPlayPause();
}

void MainWindow::onPlayPause()
{
    if (controller->isPlaying()) {
        if (controller->isPaused()) {
            controller->resume();
            playPauseBtn->setText("⏸ 暂停");
        } else {
            controller->pause();
            playPauseBtn->setText("▶ 播放");
        }
    } else {
        if (controller->isPlaying() == false) {
            controller->play();
            playPauseBtn->setText("⏸ 暂停");
            stopBtn->setEnabled(true);
        }
    }
}

void MainWindow::onStop()
{
    controller->stop();
    playPauseBtn->setText("▶ 播放");
    stopBtn->setEnabled(false);
    progressSlider->setValue(0);
    timeLabel->setText("00:00 / 00:00");
}

void MainWindow::onSeek(int value)
{
    m_isSeeking = true;
    progressSlider->setValue(value);
}

void MainWindow::onDurationChanged(int ms)
{
    m_duration = ms;
    progressSlider->setRange(0, ms);
    timeLabel->setText(formatTime(0) + " / " + formatTime(ms));
}

void MainWindow::onPositionChanged(int ms)
{
    if (!m_isSeeking) {
        progressSlider->setValue(ms);
    }
    timeLabel->setText(formatTime(ms) + " / " + formatTime(m_duration));
}

void MainWindow::onPlaybackFinished()
{
    playPauseBtn->setText("▶ 播放");
    stopBtn->setEnabled(false);
    progressSlider->setValue(0);
    timeLabel->setText("00:00 / " + formatTime(m_duration));
}

void MainWindow::onError(QString msg)
{
    QMessageBox::critical(this, "播放错误", msg);
    onStop();
}

QString MainWindow::formatTime(int ms) const
{
    int totalSec = ms / 1000;
    int min = totalSec / 60;
    int sec = totalSec % 60;
    return QString("%1:%2").arg(min, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'));
}
