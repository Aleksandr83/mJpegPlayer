// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - Video grid widget
#pragma once

#include <QWidget>
#include <QGridLayout>
#include <QList>

class Camera;

struct ActiveCameraState
{
    Camera *camera = nullptr;
    int gridRow = 0;
    int gridColumn = 0;
    int gridRowSpan = 1;
    int gridColumnSpan = 1;
};

class VideoGrid : public QWidget
{
    Q_OBJECT

public:
    explicit VideoGrid(QWidget *parent = nullptr);
    ~VideoGrid() override = default;

    void loadConfiguration(const QString &filename);

    int gridRowCount() const { return m_gridRowCount; }
    int gridColumnCount() const { return m_gridColumnCount; }

    void enterFullscreen(Camera *camera);
    void exitFullscreen();
    bool isFullscreen() const { return m_activeCameraState.camera != nullptr; }

signals:
    void fullscreenChanged(bool isFullscreen);

private:
    Camera *createCamera();
    void setupGrid(int rows, int columns);
    void addCameraToGrid(Camera *camera);

    QGridLayout *m_gridLayout;
    QList<Camera*> m_cameras;
    int m_gridRowCount = 0;
    int m_gridColumnCount = 0;

    ActiveCameraState m_activeCameraState;
};

