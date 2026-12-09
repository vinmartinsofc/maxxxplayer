#include "SingleInstance.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>

SingleInstance::SingleInstance(const QString& serverName, QObject* parent)
    : QObject(parent)
    , m_serverName(serverName)
    , m_lockFile(QDir::temp().filePath(serverName + ".lock"))
    , m_server(new QLocalServer(this))
{
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &SingleInstance::acceptConnections);
}

SingleInstance::StartResult SingleInstance::start(const QStringList& paths, QString* errorMessage)
{
    if (m_lockFile.tryLock(0)) {
        if (m_server->listen(m_serverName)) {
            return StartResult::Primary;
        }
        if (errorMessage) {
            *errorMessage = m_server->errorString();
        }
        m_lockFile.unlock();
        return StartResult::Error;
    }

    QLocalSocket client;
    client.connectToServer(m_serverName, QIODevice::WriteOnly);
    if (!client.waitForConnected(1000)) {
        if (errorMessage) {
            *errorMessage = m_server->errorString();
        }
        return StartResult::Error;
    }

    const QByteArray request =
        QJsonDocument(QJsonArray::fromStringList(paths)).toJson(QJsonDocument::Compact) + '\n';
    if (client.write(request) != request.size()
        || (client.bytesToWrite() > 0 && !client.waitForBytesWritten(1000))) {
        if (errorMessage) {
            *errorMessage = "Unable to forward the open request to the running instance.";
        }
        return StartResult::Error;
    }
    return StartResult::Forwarded;
}

void SingleInstance::acceptConnections()
{
    while (m_server->hasPendingConnections()) {
        QLocalSocket* socket = m_server->nextPendingConnection();
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
            readRequest(socket);
        });
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void SingleInstance::readRequest(QLocalSocket* socket)
{
    QByteArray request = socket->property("requestBuffer").toByteArray();
    request.append(socket->readAll());
    while (!request.isEmpty()) {
        const qsizetype delimiter = request.indexOf('\n');
        if (delimiter < 0) {
            break;
        }

        const QJsonDocument document = QJsonDocument::fromJson(request.first(delimiter));
        if (document.isArray()) {
            QStringList paths;
            for (const QJsonValue& value : document.array()) {
                if (value.isString()) {
                    paths.append(value.toString());
                }
            }
            emit openRequested(paths);
        }
        request.remove(0, delimiter + 1);
    }
    socket->setProperty("requestBuffer", request);
}
