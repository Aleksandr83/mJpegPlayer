// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port
#include "MainWindow.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_videoGrid(new VideoGrid(this))
{
    setWindowTitle("mJpegPlayer");
    setMinimumSize(320, 240);
    resize(1024, 768);
    setWindowIcon(QIcon(":/icons/mjpegPlayer.png"));
    setStyleSheet("QMainWindow { background-color: #2d2d2d; }");

    // The app starts in fullscreen (frameless on Linux); F12 switches to a
    // normal window and back.
#ifdef Q_OS_LINUX
    setWindowFlag(Qt::FramelessWindowHint, true);
    showFullScreen();
    m_isWindowFullscreen = true;
#endif

    auto *centralWidget = new QWidget(this);
    centralWidget->setStyleSheet("background-color: #2d2d2d;");
    auto *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    layout->addWidget(m_videoGrid, 1);
    
    setCentralWidget(centralWidget);
    
    setupStatusBar();

    connect(m_videoGrid, &VideoGrid::fullscreenChanged, this, &MainWindow::onFullscreenChanged);

    m_videoGrid->loadConfiguration("configuration.xml");
}

void MainWindow::onFullscreenChanged(bool isFullscreen)
{
    m_isCameraFullscreen = isFullscreen;
    statusBar()->setVisible(!isFullscreen);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_F12) {
        toggleWindowFullscreen();
        return;
    }

    if (event->key() == Qt::Key_Escape) {
        if (m_isCameraFullscreen) {
            m_videoGrid->exitFullscreen();
        } else {
            close();
        }
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::toggleWindowFullscreen()
{
    if (m_isWindowFullscreen) {
        exitWindowFullscreen();
    } else {
        enterWindowFullscreen();
    }
}

void MainWindow::enterWindowFullscreen()
{
    if (m_isWindowFullscreen)
        return;

    // Remember the normal-window geometry so F12 can restore it later.
    m_windowedGeometry = saveGeometry();

    m_isWindowFullscreen = true;

    applyWindowModeFlags(true);
    showFullScreen();
}

void MainWindow::exitWindowFullscreen()
{
    if (!m_isWindowFullscreen)
        return;

    m_isWindowFullscreen = false;

    applyWindowModeFlags(false);
    showNormal();

    if (!m_windowedGeometry.isEmpty())
        restoreGeometry(m_windowedGeometry);
}

void MainWindow::applyWindowModeFlags(bool fullscreen)
{
#ifdef Q_OS_LINUX
    // The window is frameless only while it is fullscreen; otherwise the
    // window manager decorations are needed to move/resize it.
    setWindowFlag(Qt::FramelessWindowHint, fullscreen);
#else
    Q_UNUSED(fullscreen);
#endif
}

void MainWindow::setupStatusBar()
{
    const QString labelStyle = "QLabel { color: #cccccc; padding: 2px 10px; }";
    const QString separatorStyle = "QFrame { background-color: #555555; }";

    statusBar()->setStyleSheet(
        "QStatusBar {"
        "  background-color: #2d2d2d;"
        "  border-top: 1px solid #000000;"
        "}"
        "QStatusBar::item { border: none; }"
    );

    auto *copyrightLabel = new QLabel("Copyright (c) 2021 Lukin Aleksandr (lukin.a.g.spb@gmail.com)");
    copyrightLabel->setStyleSheet(labelStyle);

    auto *separator1 = new QFrame();
    separator1->setFrameShape(QFrame::VLine);
    separator1->setStyleSheet(separatorStyle);

    auto *licenseLabel = new QLabel("freeware (open source)");
    licenseLabel->setStyleSheet(labelStyle);
    licenseLabel->setAlignment(Qt::AlignCenter);

    auto *separator2 = new QFrame();
    separator2->setFrameShape(QFrame::VLine);
    separator2->setStyleSheet(separatorStyle);

    auto *versionLabel = new QLabel("v1.0");
    versionLabel->setStyleSheet(labelStyle);
    versionLabel->setAlignment(Qt::AlignCenter);

    statusBar()->addWidget(copyrightLabel, 40);
    statusBar()->addWidget(separator1);
    statusBar()->addWidget(licenseLabel, 33);
    statusBar()->addWidget(separator2);
    statusBar()->addWidget(versionLabel, 33);
}

