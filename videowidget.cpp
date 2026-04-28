#include "videowidget.h"
#include <QOpenGLFunctions>

VideoWidget::VideoWidget(QWidget* parent)
	: QOpenGLWidget(parent)
{
}

VideoWidget::~VideoWidget()
{
	QMutexLocker locker(&mutex);
	while (!frameQueue.isEmpty()) {
		AVFrame* frame = frameQueue.dequeue();
		av_frame_free(&frame);
	}
}

void VideoWidget::setVideoSize(int w, int h)
{
	m_videoSize = QSize(w, h);
}

void VideoWidget::initializeGL()
{
	initializeOpenGLFunctions();

	program = new QOpenGLShaderProgram(this);
	program->addShaderFromSourceCode(QOpenGLShader::Vertex,
		"attribute vec2 vertexIn;"
		"attribute vec2 textureIn;"
		"varying vec2 textureOut;"
		"void main(){"
		"  gl_Position = vec4(vertexIn, 0.0, 1.0);"
		"  textureOut = textureIn;"
		"}"
	);
	program->addShaderFromSourceCode(QOpenGLShader::Fragment,
		"varying vec2 textureOut;"
		"uniform sampler2D textureY;"
		"uniform sampler2D textureU;"
		"uniform sampler2D textureV;"
		"void main(){"
		"  vec3 yuv;"
		"  vec3 rgb;"
		"  yuv.x = texture2D(textureY, textureOut).r;"
		"  yuv.y = texture2D(textureU, textureOut).r - 0.5;"
		"  yuv.z = texture2D(textureV, textureOut).r - 0.5;"
		"  rgb = mat3(1.0, 1.0, 1.0,"
		"              0.0, -0.39465, 2.03211,"
		"              1.13983, -0.58060, 0.0) * yuv;"
		"  gl_FragColor = vec4(rgb, 1.0);"
		"}"
	);
	program->link();

	textureUniform[0] = program->uniformLocation("textureY");
	textureUniform[1] = program->uniformLocation("textureU");
	textureUniform[2] = program->uniformLocation("textureV");

	glGenTextures(3, textureIds);
	for (int i = 0; i < 3; i++) {
		glBindTexture(GL_TEXTURE_2D, textureIds[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	m_vertices[0][0] = -1.0f; m_vertices[0][1] = 1.0f;
	m_vertices[1][0] = 1.0f;  m_vertices[1][1] = 1.0f;
	m_vertices[2][0] = -1.0f; m_vertices[2][1] = -1.0f;
	m_vertices[3][0] = 1.0f;  m_vertices[3][1] = -1.0f;

	m_textCoords[0][0] = 0.0f; m_textCoords[0][1] = 0.0f;
	m_textCoords[1][0] = 1.0f; m_textCoords[1][1] = 0.0f;
	m_textCoords[2][0] = 0.0f; m_textCoords[2][1] = 1.0f;
	m_textCoords[3][0] = 1.0f; m_textCoords[3][1] = 1.0f;
}

void VideoWidget::paintGL()
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	QMutexLocker locker(&mutex);
	if (frameQueue.isEmpty()) return;

	AVFrame* frame = frameQueue.dequeue();
	if (!frame) return;

	program->bind();

	for (int i = 0; i < 3; i++) {
		int texWidth  = (i == 0) ? frame->linesize[0] : frame->linesize[1];
		int dataWidth = (i == 0) ? frame->width : frame->width / 2;
		int texHeight = (i == 0) ? frame->height : frame->height / 2;
		uploadTexture(textureIds[i], texWidth, texHeight, dataWidth, frame->data[i]);
	}

	program->enableAttributeArray("vertexIn");
	program->enableAttributeArray("textureIn");
	program->setAttributeArray("vertexIn", GL_FLOAT, m_vertices, 2, 0);
	program->setAttributeArray("textureIn", GL_FLOAT, m_textCoords, 2, 0);

	glUniform1i(textureUniform[0], 0);
	glUniform1i(textureUniform[1], 1);
	glUniform1i(textureUniform[2], 2);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	program->disableAttributeArray("vertexIn");
	program->disableAttributeArray("textureIn");
	program->release();

	av_frame_free(&frame);
}

void VideoWidget::resizeGL(int w, int h)
{
	glViewport(0, 0, w, h);
}

void VideoWidget::uploadTexture(GLuint textureId, int texWidth, int texHeight, int dataWidth, const uint8_t* data)
{
	glBindTexture(GL_TEXTURE_2D, textureId);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, texWidth, texHeight, 0, GL_RED, GL_UNSIGNED_BYTE, data);
}

void VideoWidget::appendFrame(AVFrame* frame)
{
	QMutexLocker locker(&mutex);
	while (frameQueue.size() >= MAX_QUEUE_SIZE) {
		AVFrame* old = frameQueue.dequeue();
		av_frame_free(&old);
	}
	frameQueue.enqueue(frame);
	update();
}
