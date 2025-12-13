// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - Camera widget
#include "Camera.h"
#include "VideoGrid.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QResizeEvent>
#include <QTimer>

Camera::Camera(VideoGrid *videoGrid, QWidget *parent)
    : QWidget(parent)
    , m_videoGrid(videoGrid)
    , m_decoder(new MjpegDecoder(this))
{
    setupUi();

    connect(m_decoder, &MjpegDecoder::frameReady, this, &Camera::onFrameReady);
    connect(m_decoder, &MjpegDecoder::error, this, &Camera::onError);
}

void Camera::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(false);
    m_scrollArea->setAlignment(Qt::AlignCenter);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setStyleSheet(
        "QScrollArea { background-color: black; border: none; }"
        "QScrollBar:horizontal, QScrollBar:vertical {"
        "  background-color: #2d2d2d;"
        "}"
        "QScrollBar::handle:horizontal, QScrollBar::handle:vertical {"
        "  background-color: #555555;"
        "  border-radius: 4px;"
        "}"
        "QScrollBar::handle:horizontal:hover, QScrollBar::handle:vertical:hover {"
        "  background-color: #666666;"
        "}"
    );

    m_viewport = new QLabel(this);
    m_viewport->setAlignment(Qt::AlignCenter);
    m_viewport->setStyleSheet("QLabel { background-color: black; }");
    m_viewport->setScaledContents(false);
    m_scrollArea->setWidget(m_viewport);

    mainLayout->addWidget(m_scrollArea, 1);

    auto *controlPanel = new QWidget(this);
    controlPanel->setFixedHeight(30);
    controlPanel->setStyleSheet("QWidget { background-color: #1a1a1a; }");

    const QString buttonStyle = 
        "QPushButton {"
        "  background-color: #333333;"
        "  border: 1px solid #555555;"
        "  border-radius: 3px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #444444;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #222222;"
        "}";

    auto *controlLayout = new QHBoxLayout(controlPanel);
    controlLayout->setContentsMargins(4, 2, 4, 2);
    controlLayout->setSpacing(4);

    m_playButton = new QPushButton(this);
    m_playButton->setIcon(QIcon(":/icons/play.png"));
    m_playButton->setFixedSize(22, 22);
    m_playButton->setStyleSheet(buttonStyle);
    connect(m_playButton, &QPushButton::clicked, this, &Camera::play);

    m_stopButton = new QPushButton(this);
    m_stopButton->setIcon(QIcon(":/icons/stop.png"));
    m_stopButton->setFixedSize(22, 22);
    m_stopButton->setStyleSheet(buttonStyle);
    connect(m_stopButton, &QPushButton::clicked, this, &Camera::stop);

    controlLayout->addWidget(m_playButton);
    controlLayout->addWidget(m_stopButton);
    controlLayout->addStretch();

    m_sliderContainer = new QWidget(this);
    m_sliderContainer->setFixedWidth(100);
    auto *sliderLayout = new QHBoxLayout(m_sliderContainer);
    sliderLayout->setContentsMargins(0, 0, 0, 0);

    m_scaleSlider = new QSlider(Qt::Horizontal, this);
    m_scaleSlider->setRange(10, 1000);
    m_scaleSlider->setValue(100);
    connect(m_scaleSlider, &QSlider::valueChanged, this, &Camera::onScaleChanged);
    sliderLayout->addWidget(m_scaleSlider);

    m_sliderContainer->setVisible(false);
    controlLayout->addWidget(m_sliderContainer);

    m_fullscreenButton = new QPushButton(this);
    m_fullscreenButton->setIcon(QIcon(":/icons/fullscreen.png"));
    m_fullscreenButton->setFixedSize(22, 22);
    m_fullscreenButton->setStyleSheet(buttonStyle);
    connect(m_fullscreenButton, &QPushButton::clicked, this, &Camera::toggleFullscreen);

    controlLayout->addWidget(m_fullscreenButton);
    mainLayout->addWidget(controlPanel);
}

void Camera::setAutoPlay(bool autoPlay)
{
    m_autoPlay = autoPlay;
}

void Camera::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_autoPlay && m_isStopped) {
        QTimer::singleShot(100, this, &Camera::play);
    }
}

void Camera::play()
{
    if (!m_isStopped)
        return;

    QString source = m_source.trimmed();
    if (source.isEmpty())
        return;

    m_decoder->parseStream(QUrl(source));
    m_isStopped = false;
}

void Camera::stop()
{
    m_isStopped = true;
    m_decoder->stopStream();
    m_viewport->clear();
    m_viewport->setStyleSheet("QLabel { background-color: black; }");
}

void Camera::toggleFullscreen()
{
    if (m_isFullscreen) {
        exitFullscreen();
    } else {
        enterFullscreen();
    }
}

void Camera::enterFullscreen()
{
    m_isFullscreen = true;
    m_scale = 1.0;
    m_scaleSlider->setRange(100, 1000);
    m_scaleSlider->setValue(100);
    m_sliderContainer->setVisible(true);
    if (m_videoGrid) {
        m_videoGrid->enterFullscreen(this);
    }
    updateViewport();
}

void Camera::exitFullscreen()
{
    m_isFullscreen = false;
    m_sliderContainer->setVisible(false);
    m_scale = 1.0;
    m_scaleSlider->setRange(10, 1000);
    m_scaleSlider->setValue(100);
    if (m_videoGrid) {
        m_videoGrid->exitFullscreen();
    }
    updateViewport();
}

void Camera::resetFullscreenState()
{
    m_isFullscreen = false;
    m_sliderContainer->setVisible(false);
    m_scale = 1.0;
    m_scaleSlider->setRange(10, 1000);
    m_scaleSlider->setValue(100);
    updateViewport();
}

void Camera::onFrameReady(const QImage &frame)
{
    if (m_isStopped || !isVisible())
        return;

    m_currentFrame = frame;
    updateViewport();
}

void Camera::updateViewport()
{
    if (m_currentFrame.isNull())
        return;

    QSize viewportSize = m_scrollArea->viewport()->size();
    
    QSize scaledSize = m_currentFrame.size().scaled(
        viewportSize, Qt::KeepAspectRatio);
    
    int finalWidth = static_cast<int>(scaledSize.width() * m_scale);
    int finalHeight = static_cast<int>(scaledSize.height() * m_scale);

    QPixmap pixmap = QPixmap::fromImage(m_currentFrame.scaled(
        finalWidth, finalHeight,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation));

    m_viewport->setPixmap(pixmap);
    m_viewport->resize(pixmap.size());
}

void Camera::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateViewport();
}

void Camera::onError(const QString &message)
{
    if (m_showErrorMessage) {
        QMessageBox::warning(this, "Error", message);
    }

    if (m_autoReconnect && !m_isStopped) {
        stop();
        play();
    }
}

void Camera::onScaleChanged(int value)
{
    m_scale = value / 100.0;
    updateViewport();
}
