#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTcpSocket>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSqlDatabase>
#include <QTextBrowser>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QJsonArray>
#include <QStringList>
#include <QEvent>

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

private:
    // ========== 界面初始化 ==========
    void initUI();           // 构建界面布局
    void initDatabase();     // 初始化 SQLite 数据库
    void loadSettings();     // 加载 API 密钥等配置

    // ========== TCP 聊天相关 ==========
    void sendTcpMessage(const QString &content);
    void processIncomingMessage(const QByteArray &data);
    void appendChatMessage(const QString &sender, const QString &content,
                           bool isMe, const QString &sentiment = "");

    // ========== AI 对话相关 ==========
    void sendAiRequest(const QString &message);
    void onAiStreamData();
    void onAiStreamFinished();
    void parseSseChunk(const QByteArray &buffer);

    // ========== 附加 AI 功能 ==========
    void analyzeSentiment(const QString &message);
    void translateMessage(const QString &message);
    void generateSmartReplies(const QString &message);

    // ========== 数据库相关 ==========
    void saveMessage(const QString &sender, const QString &content,
                     const QString &sentiment = "");

    // ========== 界面辅助 ==========
    bool eventFilter(QObject *obj, QEvent *event) override;  // 事件过滤（Enter发送）
    QString markdownToHtml(const QString &md);                // Markdown 转 HTML
    void rebuildChatDisplay();  // 重建聊天显示区域
    QString formatMessageHtml(const QString &sender, const QString &content,
                              bool isMe, const QString &sentiment = "");

private slots:
    void onSendClicked();
    void onServerBtnClicked();
    void onConnectBtnClicked();
    void onTcpReadyRead();
    void onTcpDisconnected();

private:
    // --- 聊天显示区 ---
    QTextBrowser *m_chatDisplay;
    QTextEdit    *m_inputEdit;
    QPushButton  *m_sendBtn;

    // --- 服务器/连接控制 ---
    QPushButton  *m_serverBtn;
    QPushButton  *m_connectBtn;
    QLineEdit    *m_ipEdit;
    QLineEdit    *m_portEdit;
    QLineEdit    *m_nameEdit;
    QLabel       *m_statusLabel;

    // --- AI 功能面板 ---
    QTextBrowser *m_translateDisplay;
    QListWidget  *m_smartReplyList;
    QLabel       *m_sentimentLabel;

    // --- TCP 通信 ---
    QTcpSocket *m_tcpSocket = nullptr;

    // --- AI 服务 ---
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_aiReply = nullptr;     // 当前 AI 流式请求
    QByteArray     m_aiBuffer;              // 流式数据缓冲区
    QString        m_currentAiContent;      // 当前 AI 回复的累积内容
    int            m_aiMsgId = 0;           // AI 消息 ID（用于流式更新）

    // --- 对话历史（多轮对话上下文）---
    QJsonArray     m_chatHistory;

    // --- 数据库 ---
    QSqlDatabase   m_db;

    // --- 配置 ---
    QString m_apiKey;
    QString m_apiUrl   = "https://api.deepseek.com/chat/completions";
    QString m_model    = "deepseek-chat";
    QString m_username = "用户";

    // --- 流式输出消息计数器 ---
    int m_msgCounter = 0;

    // --- 所有聊天消息记录（用于重建 HTML 实现流式刷新）---
    QStringList m_allMessages;
};

#endif // WIDGET_H
