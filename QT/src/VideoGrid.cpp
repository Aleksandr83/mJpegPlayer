// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - Video grid widget
#include "VideoGrid.h"
#include "Camera.h"
#include <QFile>
#include <QXmlStreamReader>
#include <QCoreApplication>
#include <QDir>
#include <QMargins>

VideoGrid::VideoGrid(QWidget *parent)
    : QWidget(parent)
    , m_gridLayout(new QGridLayout(this))
{
    m_gridLayout->setContentsMargins(0, 0, 0, 0);
    m_gridLayout->setSpacing(0);
    setStyleSheet("background-color: #2d2d2d;");
}

void VideoGrid::loadConfiguration(const QString &filename)
{
    QString filePath = QDir(QCoreApplication::applicationDirPath()).filePath(filename);
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QXmlStreamReader xml(&file);

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == QString("grid")) {
                int rows = 0, cols = 0;
                while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QString("grid"))) {
                    xml.readNext();
                    if (xml.tokenType() == QXmlStreamReader::StartElement) {
                        if (xml.name() == QString("rowscount")) {
                            rows = xml.readElementText().toInt();
                        } else if (xml.name() == QString("columnscount")) {
                            cols = xml.readElementText().toInt();
                        }
                    }
                }
                setupGrid(rows, cols);
            } else if (xml.name() == QString("camera")) {
                Camera *camera = createCamera();
                QMargins margins;

                while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QString("camera"))) {
                    xml.readNext();
                    if (xml.tokenType() == QXmlStreamReader::StartElement) {
                        QString elementName = xml.name().toString();
                        QString value = xml.readElementText();

                        if (elementName == "source") {
                            camera->setSource(value);
                        } else if (elementName == "gridrow") {
                            camera->setGridRow(value.toInt());
                        } else if (elementName == "gridcolumn") {
                            camera->setGridColumn(value.toInt());
                        } else if (elementName == "gridrowspan") {
                            camera->setGridRowSpan(value.toInt());
                        } else if (elementName == "gridcolumnspan") {
                            camera->setGridColumnSpan(value.toInt());
                        } else if (elementName == "autoplay") {
                            camera->setAutoPlay(value.toLower() == "true");
                        } else if (elementName == "autoreconect") {
                            camera->setAutoReconnect(value.toLower() == "true");
                        } else if (elementName == "errormsg") {
                            camera->setShowErrorMessage(value.toLower() == "true");
                        } else if (elementName == "margin") {
                            QStringList parts = value.split(',');
                            if (parts.size() == 1) {
                                int m = parts[0].toInt();
                                margins = QMargins(m, m, m, m);
                            } else if (parts.size() == 2) {
                                margins = QMargins(parts[0].toInt(), parts[1].toInt(),
                                                   parts[0].toInt(), parts[1].toInt());
                            } else if (parts.size() == 4) {
                                margins = QMargins(parts[0].toInt(), parts[1].toInt(),
                                                   parts[2].toInt(), parts[3].toInt());
                            }
                        }
                    }
                }

                camera->setContentsMargins(margins);
                addCameraToGrid(camera);
            }
        }
    }

    file.close();
}

void VideoGrid::setupGrid(int rows, int columns)
{
    m_gridRowCount = rows;
    m_gridColumnCount = columns;

    for (int i = 0; i < rows; ++i) {
        m_gridLayout->setRowStretch(i, 1);
    }
    for (int i = 0; i < columns; ++i) {
        m_gridLayout->setColumnStretch(i, 1);
    }
}

Camera *VideoGrid::createCamera()
{
    auto *camera = new Camera(this, this);
    m_cameras.append(camera);
    return camera;
}

void VideoGrid::addCameraToGrid(Camera *camera)
{
    int rowSpan = camera->gridRowSpan() > 0 ? camera->gridRowSpan() : 1;
    int colSpan = camera->gridColumnSpan() > 0 ? camera->gridColumnSpan() : 1;

    m_gridLayout->addWidget(camera,
                            camera->gridRow(),
                            camera->gridColumn(),
                            rowSpan,
                            colSpan);
}

void VideoGrid::enterFullscreen(Camera *camera)
{
    m_activeCameraState.camera = camera;
    m_activeCameraState.gridRow = camera->gridRow();
    m_activeCameraState.gridColumn = camera->gridColumn();
    m_activeCameraState.gridRowSpan = camera->gridRowSpan();
    m_activeCameraState.gridColumnSpan = camera->gridColumnSpan();

    for (Camera *cam : m_cameras) {
        if (cam != camera) {
            cam->hide();
        }
    }

    m_gridLayout->removeWidget(camera);
    m_gridLayout->addWidget(camera, 0, 0, m_gridRowCount, m_gridColumnCount);
    
    emit fullscreenChanged(true);
}

void VideoGrid::exitFullscreen()
{
    Camera *camera = m_activeCameraState.camera;
    if (!camera)
        return;

    camera->resetFullscreenState();

    m_gridLayout->removeWidget(camera);
    m_gridLayout->addWidget(camera,
                            m_activeCameraState.gridRow,
                            m_activeCameraState.gridColumn,
                            m_activeCameraState.gridRowSpan > 0 ? m_activeCameraState.gridRowSpan : 1,
                            m_activeCameraState.gridColumnSpan > 0 ? m_activeCameraState.gridColumnSpan : 1);

    for (Camera *cam : m_cameras) {
        cam->show();
    }

    m_activeCameraState.camera = nullptr;
    
    emit fullscreenChanged(false);
}

