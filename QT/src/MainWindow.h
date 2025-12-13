// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port
#pragma once

#include <QMainWindow>
#include <QStatusBar>
#include <QKeyEvent>
#include "VideoGrid.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onFullscreenChanged(bool isFullscreen);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupStatusBar();

    VideoGrid *m_videoGrid;
    bool m_isCameraFullscreen = false;
};

