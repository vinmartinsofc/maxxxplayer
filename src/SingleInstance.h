#pragma once

#include <QLockFile>
#include <QObject>
#include <QStringList>

class QLocalServer;

class SingleInstance final : public QObject
{
    Q_OBJECT

public:
    enum class StartResult
    {
        Primary,
        Forwarded,
        Error
    };

    explicit SingleInstance(const QString& serverName, QObject* parent = nullptr);
    StartResult start(const QStringList& paths, QString* errorMessage = nullptr);

signals:
    void openRequested(const QStringList& paths);

private:
    void acceptConnections();
    void readRequest(class QLocalSocket* socket);

    QString m_serverName;
    QLockFile m_lockFile;
    QLocalServer* m_server;
};
