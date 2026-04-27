#pragma once
#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include <QObject>
#include <QString>

class VideoDecoder;
class VideoWidget;

class PlayerController : public QObject
{
	Q_OBJECT

public:
	explicit PlayerController(QObject* parent = nullptr);
	~PlayerController();

	void setVideoWidget(VideoWidget* widget);
	void openFile(const QString& path);
	void play();
	void pause();
	void resume();
	void stop();

	bool isPlaying() const { return m_isPlaying; }
	bool isPaused() const { return m_isPaused; }

signals:
	void durationChanged(int ms);
	void positionChanged(int ms);
	void playbackFinished();
	void error(QString msg);

private slots:
	void onDurationChanged(int ms);
	void onProgressChanged(int currentMs, int totalMs);
	void onDecoderFinished();
	void onDecoderError(QString msg);

private:
	VideoDecoder* m_decoder = nullptr;
	VideoWidget* m_videoWidget = nullptr;
	QString m_filePath;
	bool m_isPlaying = false;
	bool m_isPaused = false;
};

#endif // PLAYERCONTROLLER_H
