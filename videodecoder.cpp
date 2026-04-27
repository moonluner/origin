#include "videodecoder.h"

VideoDecoder::VideoDecoder(QObject* parent) : QThread(parent) {
}

VideoDecoder::~VideoDecoder() {
	stop();
	if (isRunning()) {
		wait();
	}
}

void VideoDecoder::setFilePath(const QString& path) {
	m_filePath = path;
}

void VideoDecoder::pause() {
	m_isPaused = true;
}

void VideoDecoder::resume() {
	m_isPaused = false;
	m_pauseCond.wakeAll();
}

void VideoDecoder::stop() {
	m_isStop = true;
	resume();
}

void VideoDecoder::waitForPause() {
	QMutexLocker locker(&m_pauseMutex);
	while (m_isPaused && !m_isStop) {
		m_pauseCond.wait(&m_pauseMutex);
	}
}

void VideoDecoder::syncVideoFrame(int64_t pts) {
	if (m_startTime == 0) {
		m_startTime = av_gettime() / 1000;
	}
	int64_t ptsMs = pts * 1000 / AV_TIME_BASE;
	int64_t elapsed = av_gettime() / 1000 - m_startTime;
	int64_t delay = ptsMs - elapsed;
	if (delay > 0) {
		QThread::msleep(delay);
	}
}

void VideoDecoder::run()
{
	if (!initFFmpeg()) {
		return;
	}

	m_startTime = 0;

	AVPacket* packet = av_packet_alloc();
	AVFrame* frame = av_frame_alloc();

	int ret;
	while (!m_isStop && av_read_frame(m_formatCtx, packet) >= 0) {
		waitForPause();
		if (m_isStop) break;

		if (packet->stream_index == m_videoStreamIndex) {
			ret = avcodec_send_packet(m_videoCodecCtx, packet);
			if (ret < 0) {
				qDebug() << "发送视频包到解码器失败";
				av_packet_unref(packet);
				continue;
			}
			while (ret >= 0 && !m_isStop) {
				waitForPause();
				if (m_isStop) break;

				ret = avcodec_receive_frame(m_videoCodecCtx, frame);
				if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
					break;
				} else if (ret < 0) {
					qDebug() << "从解码器接收视频帧失败";
					break;
				}

				AVFrame* outFrame = frame;
				if (m_swsCtx) {
					sws_scale(m_swsCtx,
						frame->data, frame->linesize, 0,
						frame->height,
						m_yuvFrame->data, m_yuvFrame->linesize);
					outFrame = m_yuvFrame;
					outFrame->pts = frame->pts;
					outFrame->width = frame->width;
					outFrame->height = frame->height;
				}

				syncVideoFrame(outFrame->pts);
				emit sigFrameReady(av_frame_clone(outFrame));

				int currentMs = (int)(outFrame->pts * 1000 / AV_TIME_BASE);
				emit sigProgress(currentMs, m_totalDuration);
			}
		}
		av_packet_unref(packet);
	}

	emit sigFinished();
	av_frame_free(&frame);
	av_packet_free(&packet);
	clearFFmpeg();
}

bool VideoDecoder::initFFmpeg() {
	m_formatCtx = avformat_alloc_context();
	if (avformat_open_input(&m_formatCtx, m_filePath.toUtf8().constData(), nullptr, nullptr) != 0) {
		emit sigError("无法打开视频文件: " + m_filePath);
		return false;
	}
	if (avformat_find_stream_info(m_formatCtx, nullptr) < 0) {
		emit sigError("无法获取视频流信息");
		return false;
	}

	for (unsigned int i = 0; i < m_formatCtx->nb_streams; i++) {
		if (m_formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && m_videoStreamIndex == -1) {
			m_videoStreamIndex = i;
		} else if (m_formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && m_audioStreamIndex == -1) {
			m_audioStreamIndex = i;
		}
	}

	if (m_videoStreamIndex == -1) {
		emit sigError("未找到视频流");
		return false;
	}

	AVCodecParameters* videoCodecPar = m_formatCtx->streams[m_videoStreamIndex]->codecpar;
	const AVCodec* videoCodec = avcodec_find_decoder(videoCodecPar->codec_id);
	if (!videoCodec) {
		emit sigError("不支持的视频编码格式");
		return false;
	}

	m_videoCodecCtx = avcodec_alloc_context3(videoCodec);
	if (avcodec_parameters_to_context(m_videoCodecCtx, videoCodecPar) < 0) {
		emit sigError("无法复制解码器参数");
		return false;
	}
	if (avcodec_open2(m_videoCodecCtx, videoCodec, nullptr) < 0) {
		emit sigError("无法打开解码器");
		return false;
	}

	if ((AVPixelFormat)videoCodecPar->format != AV_PIX_FMT_YUV420P) {
		m_swsCtx = sws_getContext(
			m_videoCodecCtx->width, m_videoCodecCtx->height,
			(AVPixelFormat)videoCodecPar->format,
			m_videoCodecCtx->width, m_videoCodecCtx->height,
			AV_PIX_FMT_YUV420P, SWS_BILINEAR, nullptr, nullptr, nullptr);
		if (!m_swsCtx) {
			emit sigError("无法创建颜色转换上下文");
			return false;
		}
		m_yuvFrame = av_frame_alloc();
		m_yuvFrame->format = AV_PIX_FMT_YUV420P;
		m_yuvFrame->width = m_videoCodecCtx->width;
		m_yuvFrame->height = m_videoCodecCtx->height;
		av_frame_get_buffer(m_yuvFrame, 1);
	}

	AVRational fps = m_formatCtx->streams[m_videoStreamIndex]->r_frame_rate;
	if (fps.den > 0) {
		m_fps = (double)fps.num / fps.den;
	} else {
		m_fps = 25.0;
	}

	if (m_formatCtx->duration != AV_NOPTS_VALUE) {
		m_totalDuration = (int)(m_formatCtx->duration / AV_TIME_BASE * 1000);
	} else {
		m_totalDuration = 0;
	}
	emit sigDuration(m_totalDuration);

	return true;
}

void VideoDecoder::clearFFmpeg()
{
	if (m_swsCtx) {
		sws_freeContext(m_swsCtx);
		m_swsCtx = nullptr;
	}
	if (m_yuvFrame) {
		av_frame_free(&m_yuvFrame);
	}
	if (m_videoCodecCtx) {
		avcodec_free_context(&m_videoCodecCtx);
	}
	if (m_audioCodecCtx) {
		avcodec_free_context(&m_audioCodecCtx);
	}
	if (m_formatCtx) {
		avformat_close_input(&m_formatCtx);
	}
}
