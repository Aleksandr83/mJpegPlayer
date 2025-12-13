// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - Camera widget
#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QScrollArea>
#include <QImage>
#include <QUrl>
#include "MjpegDecoder.h"

class VideoGrid;

class Camera : public QWidget
{
    Q_OBJECT

public:
    explicit Camera(VideoGrid *videoGrid, QWidget *parent = nullptr);
    ~Camera() override = default;

    void setSource(const QString &source) { m_source = source; }
    QString source() const { return m_source; }

    void setGridRow(int row) { m_gridRow = row; }
    int gridRow() const { return m_gridRow; }

    void setGridColumn(int col) { m_gridColumn = col; }
    int gridColumn() const { return m_gridColumn; }

    void setGridRowSpan(int span) { m_gridRowSpan = span; }
    int gridRowSpan() const { return m_gridRowSpan; }

    void setGridColumnSpan(int span) { m_gridColumnSpan = span; }
    int gridColumnSpan() const { return m_gridColumnSpan; }

    void setAutoPlay(bool autoPlay);
    bool autoPlay() const { return m_autoPlay; }

    void setAutoReconnect(bool reconnect) { m_autoReconnect = reconnect; }
    bool autoReconnect() const { return m_autoReconnect; }

    void setShowErrorMessage(bool show) { m_showErrorMessage = show; }
    bool showErrorMessage() const { return m_showErrorMessage; }

public slots:
    void play();
    void stop();
    void toggleFullscreen();
    void enterFullscreen();
    void exitFullscreen();
    void resetFullscreenState();

private slots:
    void onFrameReady(const QImage &frame);
    void onError(const QString &message);
    void onScaleChanged(int value);

private:
    void setupUi();
    void updateViewport();

    VideoGrid *m_videoGrid;
    MjpegDecoder *m_decoder;

    QScrollArea *m_scrollArea;
    QLabel *m_viewport;
    QPushButton *m_playButton;
    QPushButton *m_stopButton;
    QPushButton *m_fullscreenButton;
    QSlider *m_scaleSlider;
    QWidget *m_sliderContainer;

    QString m_source;
    int m_gridRow = 0;
    int m_gridColumn = 0;
    int m_gridRowSpan = 1;
    int m_gridColumnSpan = 1;
    bool m_autoPlay = false;
    bool m_autoReconnect = false;
    bool m_showErrorMessage = false;
    bool m_isFullscreen = false;
    bool m_isStopped = true;

    QImage m_currentFrame;
    double m_scale = 1.0;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
};

