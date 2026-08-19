#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QTcpSocket>
#include <QList>

// 聊天服务器类：负责监听端口、接收消息、转发给所有客户端
class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);

    // 启动服务器，监听指定端口
    bool start(quint16 port);
    // 停止服务器
    void stop();
    // 向所有已连接的客户端广播消息
    void broadcast(const QByteArray &data);

signals:
    // 当收到客户端消息时发出信号（用于显示在本地日志）
    void messageReceived(const QString &msg);
    // 服务器状态变化
    void serverStarted();
    void serverStopped();

private slots:
    // 有新客户端连接时调用
    void onNewConnection();
    // 收到数据时调用
    void onReadyRead();
    // 客户端断开连接时调用
    void onDisconnected();

private:
    QTcpServer *m_server = nullptr;       // TCP 服务器对象
    QList<QTcpSocket*> m_clients;         // 已连接的客户端列表
};

#endif // CHATSERVER_H
