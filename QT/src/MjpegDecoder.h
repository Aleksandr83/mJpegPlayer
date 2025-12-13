// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - MJPEG stream decoder
#pragma once

#include <QObject>
#include <QImage>
#include <QUrl>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QByteArray>

class MjpegDecoder : public QObject
{
    Q_OBJECT

public:
    explicit MjpegDecoder(QObject *parent = nullptr);
    ~MjpegDecoder() override;

    void parseStream(const QUrl &url);
    void parseStream(const QUrl &url, const QString &username, const QString &password);
    void stopStream();
    bool isActive() const { return m_streamActive; }

signals:
    void frameReady(const QImage &frame);
    void error(const QString &message);

private slots:
    void onReadyRead();
    void onFinished();
    void onError(QNetworkReply::NetworkError code);

private:
    void processBuffer();
    int findPattern(const QByteArray &data, const QByteArray &pattern, int start = 0);

    QNetworkAccessManager *m_networkManager;
    QNetworkReply *m_reply;
    QByteArray m_buffer;
    QByteArray m_boundary;
    bool m_streamActive;
    
    static const QByteArray JPEG_HEADER;
};

