#pragma once
#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMutex>
#include <QQueue>
#include <QSize>

extern "C" {
#include <libavutil/frame.h>
}

class VideoWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
	Q_OBJECT
public:
	explicit VideoWidget(QWidget* parent = nullptr);
	~VideoWidget();

	void setVideoSize(int w, int h);

protected:
	void initializeGL() override;
	void paintGL() override;
	void resizeGL(int w, int h) override;

private:
	QOpenGLShaderProgram* program = nullptr;
	GLuint textureUniform[3];
	GLuint textureIds[3];

	GLfloat m_vertices[4][2];
	GLfloat m_textCoords[4][2];

	QMutex mutex;
	QQueue<AVFrame*> frameQueue;
	QSize m_videoSize;

	static const int MAX_QUEUE_SIZE = 30;

	void uploadTexture(GLuint textureId, int texWidth, int texHeight, int dataWidth, const uint8_t* data);

public slots:
	void appendFrame(AVFrame* frame);
};

#endif // VIDEOWIDGET_H
