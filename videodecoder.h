#pragma once
#ifndef DECODER_H
#define DECODER_H

#include <QThread>
#include <QObject>
#include <QDebug>
#include <QMutex>
#include <QWaitCondition>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
#include <libavutil/time.h>
#include <libavutil/frame.h>
}

class VideoDecoder : public QThread
{
	Q_OBJECT

public:
	explicit VideoDecoder(QObject* parent = nullptr);
	~VideoDecoder();

	void setFilePath(const QString& path);
	void pause();
	void resume();
	void stop();

signals:
	void sigFrameReady(AVFrame* frame);
	void sigDuration(int ms);
	void sigProgress(int currentMs, int totalMs);
	void sigFinished();
	void sigError(QString msg);

protected:
	void run() override;

private:
	AVFormatContext* m_formatCtx = nullptr;
	AVCodecContext* m_videoCodecCtx = nullptr;
	AVCodecContext* m_audioCodecCtx = nullptr;
	int m_videoStreamIndex = -1;
	int m_audioStreamIndex = -1;

	QString m_filePath;

	volatile bool m_isStop = false;
	volatile bool m_isPaused = false;

	int m_totalDuration = 0;
	double m_fps = 25.0;
	int64_t m_startTime = 0;

	SwsContext* m_swsCtx = nullptr;
	AVFrame* m_yuvFrame = nullptr;

	QMutex m_pauseMutex;
	QWaitCondition m_pauseCond;

	bool initFFmpeg();
	void clearFFmpeg();
	void waitForPause();
	void syncVideoFrame(int64_t pts);
};

#endif // DECODER_H
