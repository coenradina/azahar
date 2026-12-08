// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>

class QTcpServer;
class QTcpSocket;

/// Serves the 3DS touch screen to a phone's browser over the local network.
/// It only listens while started, and every request must carry a random token.
class PhoneServer : public QObject {
    Q_OBJECT

public:
    explicit PhoneServer(QObject* parent = nullptr);
    ~PhoneServer() override;

    bool Start();
    void Stop();
    bool IsRunning() const;
    bool IsConnected() const;
    QString Url() const;
    void SendFrame(const QImage& image);

signals:
    void StateChanged();
    void Touched(float x, float y);
    void TouchReleased();
    /// Circle Pad position, each axis from -1 to 1 with up and right positive
    void CirclePadMoved(float x, float y);

private:
    void OnNewConnection();
    void OnReadyRead(QTcpSocket* socket);
    void HandleRequest(QTcpSocket* socket, const QByteArray& head);
    void HandleFrames(QTcpSocket* socket);
    void HandleMessage(const QByteArray& message);
    void SendWs(int opcode, const QByteArray& payload);
    void ReleaseInputs();

    QTcpServer* server;
    QPointer<QTcpSocket> client;
    QImage waiting_frame; ///< Newest picture, held until Wi-Fi catches up
    QHash<QTcpSocket*, QByteArray> buffers;
    QSet<int> held;
    QString token;
    QString address;
};
