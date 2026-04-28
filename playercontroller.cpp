#include "playercontroller.h"
#include "videodecoder.h"
#include "videowidget.h"

PlayerController::PlayerController(QObject* parent)
	: QObject(parent)
{
}

PlayerController::~PlayerController() {
	stop();
}

void PlayerController::setVideoWidget(VideoWidget* widget) {
	m_videoWidget = widget;
}

void PlayerController::openFile(const QString& path) {
	m_filePath = path;
}

void PlayerController::play() {
	if (m_filePath.isEmpty()) return;

	stop();

	m_decoder = new VideoDecoder(this);
	m_decoder->setFilePath(m_filePath);

	connect(m_decoder, &VideoDecoder::sigDuration, this, &PlayerController::onDurationChanged);
	connect(m_decoder, &VideoDecoder::sigProgress, this, &PlayerController::onProgressChanged);
	connect(m_decoder, &VideoDecoder::sigFinished, this, &PlayerController::onDecoderFinished);
	connect(m_decoder, &VideoDecoder::sigError, this, &PlayerController::onDecoderError);
	connect(m_decoder, &VideoDecoder::sigFrameReady, m_videoWidget, &VideoWidget::appendFrame);

	m_decoder->start();
	m_isPlaying = true;
	m_isPaused = false;
}

void PlayerController::pause() {
	if (m_decoder && m_isPlaying && !m_isPaused) {
		m_decoder->pause();
		m_isPaused = true;
	}
}

void PlayerController::resume() {
	if (m_decoder && m_isPaused) {
		m_decoder->resume();
		m_isPaused = false;
	}
}

void PlayerController::stop() {
	if (m_decoder) {
		m_decoder->stop();
		m_decoder->wait();
		m_decoder->deleteLater();
		m_decoder = nullptr;
	}
	m_isPlaying = false;
	m_isPaused = false;
}

void PlayerController::onDurationChanged(int ms) {
	emit durationChanged(ms);
}

void PlayerController::onProgressChanged(int currentMs, int totalMs) {
	emit positionChanged(currentMs);
}

void PlayerController::onDecoderFinished() {
	m_isPlaying = false;
	m_isPaused = false;
	emit playbackFinished();
}

void PlayerController::onDecoderError(QString msg) {
	m_isPlaying = false;
	m_isPaused = false;
	emit error(msg);
}
