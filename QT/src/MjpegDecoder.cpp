// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port - MJPEG stream decoder
#include "MjpegDecoder.h"
#include <QAuthenticator>

const QByteArray MjpegDecoder::JPEG_HEADER = QByteArray::fromHex("FFD8");

MjpegDecoder::MjpegDecoder(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_reply(nullptr)
    , m_streamActive(false)
{
}

MjpegDecoder::~MjpegDecoder()
{
    stopStream();
}

void MjpegDecoder::parseStream(const QUrl &url)
{
    parseStream(url, QString(), QString());
}

void MjpegDecoder::parseStream(const QUrl &url, const QString &username, const QString &password)
{
    stopStream();
    m_buffer.clear();
    m_boundary.clear();

    QNetworkRequest request(url);
    request.setRawHeader("Connection", "keep-alive");

    if (!username.isEmpty() || !password.isEmpty()) {
        QString credentials = username + ":" + password;
        QByteArray data = credentials.toUtf8().toBase64();
        request.setRawHeader("Authorization", "Basic " + data);
    }

    m_reply = m_networkManager->get(request);
    m_streamActive = true;

    connect(m_reply, &QNetworkReply::readyRead, this, &MjpegDecoder::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &MjpegDecoder::onFinished);
    connect(m_reply, &QNetworkReply::errorOccurred, this, &MjpegDecoder::onError);
}

void MjpegDecoder::stopStream()
{
    m_streamActive = false;
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
}

void MjpegDecoder::onReadyRead()
{
    if (!m_streamActive || !m_reply)
        return;

    if (m_boundary.isEmpty()) {
        QString contentType = m_reply->header(QNetworkRequest::ContentTypeHeader).toString();
        int boundaryIndex = contentType.indexOf("boundary=");
        if (boundaryIndex != -1) {
            QString boundary = contentType.mid(boundaryIndex + 9);
            boundary = boundary.remove('"');
            if (!boundary.startsWith("--"))
                boundary = "--" + boundary;
            m_boundary = boundary.toUtf8();
        }
    }

    m_buffer.append(m_reply->readAll());
    processBuffer();
}

void MjpegDecoder::processBuffer()
{
    while (m_streamActive) {
        int jpegStart = findPattern(m_buffer, JPEG_HEADER);
        if (jpegStart == -1)
            break;

        int jpegEnd = -1;
        if (!m_boundary.isEmpty()) {
            jpegEnd = findPattern(m_buffer, m_boundary, jpegStart);
        } else {
            jpegEnd = findPattern(m_buffer, JPEG_HEADER, jpegStart + 2);
        }

        if (jpegEnd == -1)
            break;

        QByteArray frameData = m_buffer.mid(jpegStart, jpegEnd - jpegStart);
        m_buffer = m_buffer.mid(jpegEnd);

        QImage frame;
        if (frame.loadFromData(frameData, "JPEG")) {
            emit frameReady(frame);
        }
    }

    if (m_buffer.size() > 10 * 1024 * 1024) {
        m_buffer = m_buffer.right(1024 * 1024);
    }
}

void MjpegDecoder::onFinished()
{
    if (m_streamActive) {
        emit error("Stream finished unexpectedly");
    }
}

void MjpegDecoder::onError(QNetworkReply::NetworkError code)
{
    Q_UNUSED(code)
    if (m_reply) {
        emit error(m_reply->errorString());
    }
}

int MjpegDecoder::findPattern(const QByteArray &data, const QByteArray &pattern, int start)
{
    return data.indexOf(pattern, start);
}

