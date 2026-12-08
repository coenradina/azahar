// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <algorithm>
#include <cmath>
#include <QBuffer>
#include <QCryptographicHash>
#include <QHostAddress>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include "citra_qt/two_screens/control_keys.h"
#include "citra_qt/two_screens/phone_page.h"
#include "citra_qt/two_screens/phone_server.h"
#include "common/settings.h"

namespace {
constexpr quint16 DefaultPort = 8573;
constexpr int MaxSockets = 16;
constexpr qsizetype MaxRequest = 16 * 1024;
constexpr qsizetype MaxMessage = 1024;
constexpr qint64 MaxQueued = 96 * 1024;

bool IsLocal(const QHostAddress& address) {
    bool ok = false;
    const quint32 ip = address.toIPv4Address(&ok);
    return ok && (address.isLoopback() || (ip >> 24) == 10 || (ip >> 20) == 0xAC1 ||
                  (ip >> 16) == 0xC0A8 || (ip >> 16) == 0xA9FE);
}

QString FindAddress() {
    QString fallback;
    for (const auto& iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!flags.testFlag(QNetworkInterface::IsRunning) ||
            flags.testFlag(QNetworkInterface::IsLoopBack) ||
            flags.testFlag(QNetworkInterface::IsPointToPoint)) {
            continue;
        }
        for (const auto& entry : iface.addressEntries()) {
            if (!IsLocal(entry.ip())) {
                continue;
            }
            // en0 is Wi-Fi on most Macs
            if (iface.name() == QStringLiteral("en0")) {
                return entry.ip().toString();
            }
            if (fallback.isEmpty()) {
                fallback = entry.ip().toString();
            }
        }
    }
    return fallback;
}

QByteArray Header(const QByteArray& head, const QByteArray& name) {
    for (const QByteArray& line : head.split('\n')) {
        const qsizetype colon = line.indexOf(':');
        if (colon > 0 && line.left(colon).trimmed().toLower() == name) {
            return line.mid(colon + 1).trimmed();
        }
    }
    return {};
}

bool IsValidControl(int id) {
    return (id >= 0 && id < Settings::NativeButton::NumButtons &&
            id != Settings::NativeButton::Power) ||
           (id >= ControlKeys::CirclePad && id < ControlKeys::CirclePad + 4) ||
           (id >= ControlKeys::CStick && id < ControlKeys::CStick + 4);
}

/// Fills in the keyboard key of each control, so the page can show it.
QByteArray BuildPage() {
    QJsonObject keys;
    for (int id = 0; id < ControlKeys::CStick + 4; ++id) {
        if (IsValidControl(id) && ControlKeys::KeyCode(id) != 0) {
            keys.insert(QString::number(id), ControlKeys::KeyName(id));
        }
    }
    QByteArray json = QJsonDocument(keys).toJson(QJsonDocument::Compact);
    json.replace('<', "\\u003c"); // The keys sit inside a script tag
    return QByteArray(PhonePage).replace("/*KEYS*/{}", json);
}
} // namespace

PhoneServer::PhoneServer(QObject* parent) : QObject(parent), server(new QTcpServer(this)) {
    connect(server, &QTcpServer::newConnection, this, &PhoneServer::OnNewConnection);
}

PhoneServer::~PhoneServer() {
    blockSignals(true);
    Stop();
}

bool PhoneServer::Start() {
    if (IsRunning()) {
        return true;
    }
    address = FindAddress();
    if (address.isEmpty()) {
        return false;
    }
    quint32 random[4];
    QRandomGenerator::system()->fillRange(random);
    token = QString::fromLatin1(
        QByteArray(reinterpret_cast<const char*>(random), sizeof(random)).toHex());
    // Listen only on the chosen network address
    const QHostAddress host(address);
    const bool ok = server->listen(host, DefaultPort) || server->listen(host, 0);
    emit StateChanged();
    return ok;
}

void PhoneServer::Stop() {
    server->close();
    const auto sockets = buffers.keys();
    for (QTcpSocket* socket : sockets) {
        socket->abort();
    }
    ReleaseInputs();
    emit StateChanged();
}

bool PhoneServer::IsRunning() const {
    return server->isListening();
}

bool PhoneServer::IsConnected() const {
    return !client.isNull();
}

QString PhoneServer::Url() const {
    return QStringLiteral("http://%1:%2/%3").arg(address).arg(server->serverPort()).arg(token);
}

void PhoneServer::OnNewConnection() {
    while (QTcpSocket* socket = server->nextPendingConnection()) {
        if (!IsLocal(socket->peerAddress()) || buffers.size() >= MaxSockets) {
            socket->abort();
            socket->deleteLater();
            continue;
        }
        buffers.insert(socket, {});
        socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { OnReadyRead(socket); });
        connect(socket, &QTcpSocket::bytesWritten, this, [this, socket] {
            if (client == socket && !waiting_frame.isNull()) {
                SendFrame(QImage(waiting_frame));
            }
        });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            buffers.remove(socket);
            if (client == socket) {
                client = nullptr;
                ReleaseInputs();
                emit StateChanged();
            }
            socket->deleteLater();
        });
        // Drop connections that never finish the handshake
        QTimer::singleShot(10000, socket, [this, socket] {
            if (client != socket) {
                socket->abort();
            }
        });
    }
}

void PhoneServer::OnReadyRead(QTcpSocket* socket) {
    if (!buffers.contains(socket)) {
        return;
    }
    QByteArray& buffer = buffers[socket];
    buffer += socket->readAll();
    if (buffer.size() > MaxRequest) {
        socket->abort();
        return;
    }
    if (client != socket) {
        const qsizetype end = buffer.indexOf("\r\n\r\n");
        if (end < 0) {
            return;
        }
        const QByteArray head = buffer.left(end);
        buffer.remove(0, end + 4);
        HandleRequest(socket, head);
    }
    if (client == socket) {
        HandleFrames(socket);
    }
}

void PhoneServer::HandleRequest(QTcpSocket* socket, const QByteArray& head) {
    const auto parts = head.left(head.indexOf('\r')).split(' ');
    const QByteArray path = parts.size() >= 2 ? parts[1] : QByteArray{};
    const QByteArray base = '/' + token.toLatin1();
    const auto reply = [socket](const QByteArray& status, const QByteArray& body) {
        socket->write("HTTP/1.1 " + status +
                      "\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\n"
                      "Referrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
                      "Connection: close\r\nContent-Length: " +
                      QByteArray::number(body.size()) + "\r\n\r\n" + body);
        socket->disconnectFromHost();
    };
    if (parts[0] == "GET" && path == base) {
        reply("200 OK", BuildPage());
        return;
    }
    const QByteArray key = Header(head, "sec-websocket-key");
    if (parts[0] != "GET" || path != base + "/ws" || key.isEmpty() ||
        Header(head, "origin") != "http://" + Header(head, "host")) {
        reply("404 Not Found", "Not found");
        return;
    }
    const QByteArray accept =
        QCryptographicHash::hash(QByteArray(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"),
                                 QCryptographicHash::Sha1)
            .toBase64();
    socket->write("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                  "Sec-WebSocket-Accept: " +
                  accept + "\r\n\r\n");
    // One phone at a time: the newest connection wins
    if (QTcpSocket* old = client) {
        client = nullptr;
        ReleaseInputs();
        old->abort();
    }
    client = socket;
    waiting_frame = {};
    emit StateChanged();
}

void PhoneServer::HandleFrames(QTcpSocket* socket) {
    while (client == socket) {
        QByteArray& buffer = buffers[socket];
        if (buffer.size() < 2) {
            return;
        }
        const auto byte = [&buffer](qsizetype i) { return static_cast<quint8>(buffer[i]); };
        const int opcode = byte(0) & 0x0F;
        qsizetype length = byte(1) & 0x7F;
        qsizetype pos = 2;
        if (length == 126) {
            if (buffer.size() < 4) {
                return;
            }
            length = (byte(2) << 8) | byte(3);
            pos = 4;
        }
        // Browsers always mask, and the page only sends short unfragmented messages
        if (!(byte(0) & 0x80) || !(byte(1) & 0x80) || length > MaxMessage) {
            socket->abort();
            return;
        }
        if (buffer.size() < pos + 4 + length) {
            return;
        }
        QByteArray payload = buffer.mid(pos + 4, length);
        for (qsizetype i = 0; i < length; ++i) {
            payload[i] = static_cast<char>(payload[i] ^ buffer[pos + i % 4]);
        }
        buffer.remove(0, pos + 4 + length);
        if (opcode == 0x8) {
            socket->disconnectFromHost();
            return;
        } else if (opcode == 0x9) {
            SendWs(0xA, payload.left(125));
        } else if (opcode == 0x1) {
            HandleMessage(payload);
        }
    }
}

void PhoneServer::HandleMessage(const QByteArray& message) {
    const auto parts = message.split(' ');
    if (parts[0] == "t" && parts.size() == 3) {
        bool ok_x = false, ok_y = false;
        const float x = parts[1].toFloat(&ok_x);
        const float y = parts[2].toFloat(&ok_y);
        if (ok_x && ok_y && std::isfinite(x) && std::isfinite(y)) {
            emit Touched(std::clamp(x, 0.0f, 0.999f), std::clamp(y, 0.0f, 0.999f));
        }
    } else if (parts[0] == "a" && parts.size() == 3) {
        bool ok_x = false, ok_y = false;
        const float x = parts[1].toFloat(&ok_x);
        const float y = parts[2].toFloat(&ok_y);
        if (ok_x && ok_y && std::isfinite(x) && std::isfinite(y)) {
            emit CirclePadMoved(std::clamp(x, -1.0f, 1.0f), std::clamp(y, -1.0f, 1.0f));
        }
    } else if (parts[0] == "r") {
        emit TouchReleased();
    } else if (parts[0] == "k" && parts.size() == 3) {
        bool ok = false;
        const int id = parts[1].toInt(&ok);
        if (!ok || !IsValidControl(id)) {
            return;
        }
        const bool down = parts[2] == "1";
        if (down) {
            held.insert(id);
        } else {
            held.remove(id);
        }
        ControlKeys::Press(id, down);
    }
}

void PhoneServer::SendFrame(const QImage& image) {
    if (!client) {
        return;
    }
    // Keep only the newest picture when Wi-Fi falls behind, so it never lags
    if (client->bytesToWrite() > MaxQueued) {
        waiting_frame = image;
        return;
    }
    waiting_frame = {};
    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    if (image.save(&buffer, "JPG", 80)) {
        SendWs(0x2, jpeg);
    }
}

void PhoneServer::SendWs(int opcode, const QByteArray& payload) {
    if (!client) {
        return;
    }
    QByteArray head;
    head += static_cast<char>(0x80 | opcode);
    const quint64 size = payload.size();
    if (size < 126) {
        head += static_cast<char>(size);
    } else if (size < 65536) {
        head += static_cast<char>(126);
        head += static_cast<char>(size >> 8);
        head += static_cast<char>(size);
    } else {
        head += static_cast<char>(127);
        for (int shift = 56; shift >= 0; shift -= 8) {
            head += static_cast<char>(size >> shift);
        }
    }
    client->write(head + payload);
}

void PhoneServer::ReleaseInputs() {
    for (const int id : std::as_const(held)) {
        ControlKeys::Press(id, false);
    }
    held.clear();
    emit TouchReleased();
    emit CirclePadMoved(0.0f, 0.0f);
}
