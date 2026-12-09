// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port
#pragma once

#include <QMainWindow>
#include <QStatusBar>
#include <QKeyEvent>
#include <QByteArray>
#include "VideoGrid.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    // Toggle between fullscreen and normal windowed mode (F12).
    void toggleWindowFullscreen();
    void enterWindowFullscreen();
    void exitWindowFullscreen();
    bool isWindowFullscreen() const { return m_isWindowFullscreen; }

private slots:
    void onFullscreenChanged(bool isFullscreen);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupStatusBar();
    void applyWindowModeFlags(bool fullscreen);

    VideoGrid *m_videoGrid;
    bool m_isCameraFullscreen = false;
    bool m_isWindowFullscreen = false;
    QByteArray m_windowedGeometry;
};

