#include "chatserver.h"
#include <QJsonDocument>
#include <QJsonObject>

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
{
    // 创建 TCP 服务器对象
    m_server = new QTcpServer(this);

    // 当有新客户端连接时，调用 onNewConnection 槽函数
    connect(m_server, &QTcpServer::newConnection,
            this, &ChatServer::onNewConnection);
}

bool ChatServer::start(quint16 port)
{
    // 开始监听指定端口，如果端口被占用会返回 false
    if (m_server->listen(QHostAddress::Any, port)) {
        emit serverStarted();
        return true;
    }
    return false;
}

void ChatServer::stop()
{
    // 关闭所有客户端连接
    for (auto *client : m_clients) {
        client->disconnectFromHost();
        client->deleteLater();
    }
    m_clients.clear();
    m_server->close();
    emit serverStopped();
}

void ChatServer::broadcast(const QByteArray &data)
{
    // 遍历所有已连接的客户端，逐个发送数据
    for (auto *client : m_clients) {
        if (client->state() == QAbstractSocket::ConnectedState) {
            client->write(data);
            // 添加换行符作为消息分隔标记
            client->write("\n");
        }
    }
}

void ChatServer::onNewConnection()
{
    // 接受新的客户端连接
    QTcpSocket *client = m_server->nextPendingConnection();
    if (!client) return;

    // 将客户端添加到列表
    m_clients.append(client);

    // 连接信号槽：当该客户端发送数据时调用 onReadyRead
    connect(client, &QTcpSocket::readyRead,
            this, &ChatServer::onReadyRead);
    // 连接信号槽：当该客户端断开时调用 onDisconnected
    connect(client, &QTcpSocket::disconnected,
            this, &ChatServer::onDisconnected);

    emit messageReceived(QString("[服务器] 新客户端连接，当前共 %1 个客户端")
                         .arg(m_clients.size()));
}

void ChatServer::onReadyRead()
{
    // 获取发送数据的客户端
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (!client) return;

    // 读取所有数据，按行分割（每行是一条完整的 JSON 消息）
    while (client->canReadLine()) {
        QByteArray line = client->readLine().trimmed();
        if (line.isEmpty()) continue;

        // 解析 JSON 消息
        QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isObject()) {
            QJsonObject obj = doc.object();
            QString senderName = obj["sender"].toString();
            QString content = obj["content"].toString();

            // 在服务器日志中显示收到的消息
            emit messageReceived(QString("[%1]: %2").arg(senderName, content));

            // 将消息广播给所有其他客户端
            broadcast(line);
        }
    }
}

void ChatServer::onDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (!client) return;

    m_clients.removeOne(client);
    emit messageReceived(QString("[服务器] 客户端断开，剩余 %1 个客户端")
                         .arg(m_clients.size()));
    client->deleteLater();
}
