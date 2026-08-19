#include "widget.h"
#include "chatserver.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSqlQuery>
#include <QSqlError>
#include <QSettings>
#include <QScrollBar>
#include <QDateTime>
#include <QHostAddress>
#include <QNetworkRequest>
#include <QUrl>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QRegularExpression>

// ============================================================
// 构造函数：程序启动时自动调用
// ============================================================
Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    initUI();        // 第1步：构建界面
    initDatabase();  // 第2步：初始化数据库
    loadSettings();  // 第3步：加载配置（API密钥等）
}

Widget::~Widget()
{
    if (m_tcpSocket) {
        m_tcpSocket->disconnectFromHost();
    }
    if (m_aiReply) {
        m_aiReply->abort();
    }
}

// ============================================================
// 界面初始化：用纯代码创建所有 UI 控件
// 讲解：因为不使用 .ui 文件设计器，所以用 C++ 代码手动创建
//       每个控件（按钮、文本框等）并设置布局
// ============================================================
void Widget::initUI()
{
    setWindowTitle("AI 智能聊天助手");
    resize(1050, 720);
    setStyleSheet("QWidget { background-color: #f0f2f5; font-family: 'Microsoft YaHei', 'Segoe UI', sans-serif; }");

    // ---- 顶部控制栏（模仿现代聊天应用的顶部栏）----
    m_serverBtn  = new QPushButton("启动服务器");
    m_connectBtn = new QPushButton("连接服务器");
    m_ipEdit     = new QLineEdit("127.0.0.1");
    m_portEdit   = new QLineEdit("1234");
    m_nameEdit   = new QLineEdit("用户");
    m_statusLabel = new QLabel("状态: 未连接");

    m_ipEdit->setFixedWidth(110);
    m_portEdit->setFixedWidth(60);
    m_nameEdit->setFixedWidth(80);

    // 统一输入框样式
    QString editStyle = "QLineEdit { border: 1px solid #d0d0d0; border-radius: 4px; "
                        "padding: 4px 8px; background: white; }"
                        "QLineEdit:focus { border-color: #4a90d9; }";
    m_ipEdit->setStyleSheet(editStyle);
    m_portEdit->setStyleSheet(editStyle);
    m_nameEdit->setStyleSheet(editStyle);

    // 统一按钮样式
    QString btnStyle = "QPushButton { background-color: #f0f0f0; border: 1px solid #d0d0d0; "
                       "border-radius: 4px; padding: 5px 12px; font-size: 13px; }"
                       "QPushButton:hover { background-color: #e4e4e4; }"
                       "QPushButton:pressed { background-color: #d0d0d0; }";
    m_serverBtn->setStyleSheet(btnStyle);
    m_connectBtn->setStyleSheet(btnStyle);

    m_statusLabel->setStyleSheet("QLabel { color: #666; font-size: 13px; }");

    auto *controlLayout = new QHBoxLayout;
    controlLayout->setContentsMargins(12, 8, 12, 8);
    controlLayout->setSpacing(8);
    controlLayout->addWidget(new QLabel("昵称:"));
    controlLayout->addWidget(m_nameEdit);
    controlLayout->addWidget(m_serverBtn);
    controlLayout->addWidget(new QLabel("IP:"));
    controlLayout->addWidget(m_ipEdit);
    controlLayout->addWidget(new QLabel("端口:"));
    controlLayout->addWidget(m_portEdit);
    controlLayout->addWidget(m_connectBtn);
    controlLayout->addWidget(m_statusLabel);
    controlLayout->addStretch();

    // 顶部栏容器（白色背景 + 阴影效果）
    auto *controlContainer = new QWidget;
    controlContainer->setLayout(controlLayout);
    controlContainer->setStyleSheet("QWidget { background: white; border-radius: 8px; }"
                                     "QWidget:hover { background: #fafafa; }");

    // ---- 中间聊天显示区 ----
    m_chatDisplay = new QTextBrowser;
    m_chatDisplay->setOpenLinks(false);
    m_chatDisplay->setStyleSheet(
        "QTextBrowser {"
        "  background-color: #f7f8fa;"
        "  border: none;"
        "  border-radius: 12px;"
        "  padding: 16px;"
        "  font-size: 14px;"
        "}");

    // ---- 底部输入区（模仿现代聊天输入框）----
    m_inputEdit = new QTextEdit;
    m_inputEdit->setPlaceholderText("输入消息...  (Enter 发送，Shift+Enter 换行)");
    m_inputEdit->setMaximumHeight(90);
    m_inputEdit->setMinimumHeight(60);
    m_inputEdit->setStyleSheet(
        "QTextEdit {"
        "  background-color: white;"
        "  border: 1px solid #d9d9d9;"
        "  border-radius: 10px;"
        "  padding: 10px 14px;"
        "  font-size: 14px;"
        "  outline: none;"
        "}"
        "QTextEdit:focus { border-color: #4a90d9; border-width: 2px; }"
        "QTextEdit:hover { border-color: #4a90d9; }");

    // 安装事件过滤器：Enter 发送，Shift+Enter 换行
    m_inputEdit->installEventFilter(this);

    m_sendBtn = new QPushButton("发送");
    m_sendBtn->setFixedSize(90, 52);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    m_sendBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #4a90d9;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 10px;"
        "  font-size: 15px;"
        "  font-weight: bold;"
        "  padding: 8px 16px;"
        "}"
        "QPushButton:hover { background-color: #3a7bc8; }"
        "QPushButton:pressed { background-color: #2a6ab8; }");

    auto *inputLayout = new QHBoxLayout;
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(10);
    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(m_sendBtn);

    // 输入区容器
    auto *inputContainer = new QWidget;
    inputContainer->setLayout(inputLayout);

    // ---- 右侧 AI 功能面板（更精致的卡片式设计）----
    auto *translateGroup = new QGroupBox("实时翻译");
    m_translateDisplay = new QTextBrowser;
    m_translateDisplay->setMaximumHeight(120);
    m_translateDisplay->setStyleSheet(
        "QTextBrowser { background-color: #fffef5; border: none; border-radius: 6px; padding: 8px; font-size: 13px; }");
    translateGroup->setStyleSheet(
        "QGroupBox { background: white; border: 1px solid #e8e8e8; border-radius: 8px; "
        "margin-top: 12px; padding-top: 16px; font-weight: bold; font-size: 13px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #555; }");
    auto *tLayout = new QVBoxLayout(translateGroup);
    tLayout->addWidget(m_translateDisplay);

    auto *replyGroup = new QGroupBox("智能回复建议");
    m_smartReplyList = new QListWidget;
    m_smartReplyList->setMaximumHeight(130);
    m_smartReplyList->setCursor(Qt::PointingHandCursor);
    m_smartReplyList->setStyleSheet(
        "QListWidget { background-color: #f5fff5; border: none; border-radius: 6px; font-size: 13px; }"
        "QListWidget::item { padding: 8px 10px; border-bottom: 1px solid #e8f5e8; }"
        "QListWidget::item:hover { background-color: #e0f5e0; border-radius: 4px; }"
        "QListWidget::item:selected { background-color: #d0f0d0; }"
        "QListWidget QScrollBar:vertical { border: none; background: #f0f0f0; width: 8px; border-radius: 4px; margin: 0px; }"
        "QListWidget QScrollBar::handle:vertical { background: #c0c0c0; border-radius: 4px; min-height: 20px; }"
        "QListWidget QScrollBar::handle:vertical:hover { background: #a0a0a0; }"
        "QListWidget QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
        "QListWidget QScrollBar:horizontal { border: none; background: #f0f0f0; height: 8px; border-radius: 4px; margin: 0px; }"
        "QListWidget QScrollBar::handle:horizontal { background: #c0c0c0; border-radius: 4px; min-width: 20px; }"
        "QListWidget QScrollBar::handle:horizontal:hover { background: #a0a0a0; }"
        "QListWidget QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }");
    replyGroup->setStyleSheet(
        "QGroupBox { background: white; border: 1px solid #e8e8e8; border-radius: 8px; "
        "margin-top: 12px; padding-top: 16px; font-weight: bold; font-size: 13px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #555; }");
    auto *rLayout = new QVBoxLayout(replyGroup);
    rLayout->addWidget(m_smartReplyList);

    auto *sentimentGroup = new QGroupBox("情感分析");
    m_sentimentLabel = new QLabel("等待消息...");
    m_sentimentLabel->setStyleSheet("font-size: 15px; padding: 8px; font-weight: bold;");
    sentimentGroup->setStyleSheet(
        "QGroupBox { background: white; border: 1px solid #e8e8e8; border-radius: 8px; "
        "margin-top: 12px; padding-top: 16px; font-weight: bold; font-size: 13px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #555; }");
    auto *sLayout = new QVBoxLayout(sentimentGroup);
    sLayout->addWidget(m_sentimentLabel);

    // 右侧面板总布局
    auto *aiPanel = new QVBoxLayout;
    aiPanel->setContentsMargins(0, 0, 0, 0);
    aiPanel->setSpacing(0);
    aiPanel->addWidget(translateGroup);
    aiPanel->addWidget(replyGroup);
    aiPanel->addWidget(sentimentGroup);
    aiPanel->addStretch();

    // ---- 主布局：左右分栏 ----
    auto *mainLayout = new QHBoxLayout;
    mainLayout->setContentsMargins(12, 0, 12, 12);
    mainLayout->setSpacing(12);

    auto *leftLayout = new QVBoxLayout;
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(10);
    leftLayout->addWidget(controlContainer);
    leftLayout->addWidget(m_chatDisplay, 1);
    leftLayout->addWidget(inputContainer);
    mainLayout->addLayout(leftLayout, 3);
    mainLayout->addLayout(aiPanel, 1);

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);
    outerLayout->addLayout(mainLayout);

    // ---- 连接信号与槽 ----
    connect(m_sendBtn,    &QPushButton::clicked, this, &Widget::onSendClicked);
    connect(m_serverBtn,  &QPushButton::clicked, this, &Widget::onServerBtnClicked);
    connect(m_connectBtn, &QPushButton::clicked, this, &Widget::onConnectBtnClicked);

    // 智能回复列表：点击某条建议自动填入输入框
    connect(m_smartReplyList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
                m_inputEdit->setPlainText(item->text());
                m_inputEdit->setFocus();
            });

    // 初始化网络管理器
    m_nam = new QNetworkAccessManager(this);
}

// ============================================================
// 数据库初始化：创建 SQLite 数据库和消息表
// 讲解：SQLite 是轻量级嵌入式数据库，不需要安装额外软件
//       数据保存在本地文件中（chat.db）
// ============================================================
void Widget::initDatabase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("chat.db");
    if (m_db.open()) {
        QSqlQuery query;
        // 创建消息表：发送者、内容、时间戳、情感标签
        query.exec("CREATE TABLE IF NOT EXISTS messages ("
                   "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                   "sender TEXT, content TEXT, "
                   "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP, "
                   "sentiment TEXT)");
    }
}

// ============================================================
// 加载配置：从 config.ini 文件读取 API 密钥
// 讲解：QSettings 可以自动读写 INI 格式的配置文件
//       首次运行时会自动创建 config.ini 文件
// ============================================================
void Widget::loadSettings()
{
    // 使用程序所在目录查找 config.ini，确保无论从哪里运行都能找到
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    m_apiKey = settings.value("ai/api_key", "").toString();
    m_apiUrl = settings.value("ai/api_url",
                              "https://api.deepseek.com/chat/completions").toString();
    m_model  = settings.value("ai/model", "deepseek-chat").toString();

    // 如果配置文件不存在，写入默认值供用户编辑
    if (m_apiKey.isEmpty()) {
        settings.setValue("ai/api_key", "");
        settings.setValue("ai/api_url", "https://api.deepseek.com/chat/completions");
        settings.setValue("ai/model", "deepseek-chat");
    }
}

// ============================================================
// 服务器按钮：启动/停止内嵌的 TCP 聊天服务器
// 讲解：一个程序既可以当服务器，也可以当客户端
//       演示时：开两个程序，一个启动服务器，另一个连接
// ============================================================
void Widget::onServerBtnClicked()
{
    static ChatServer *server = nullptr;

    if (!server) {
        server = new ChatServer(this);
        // 服务器日志显示在聊天区域
        connect(server, &ChatServer::messageReceived, this,
                [this](const QString &msg) {
                    appendChatMessage("系统", msg, false);
                });
    }

    if (m_serverBtn->text() == "启动服务器") {
        quint16 port = m_portEdit->text().toUShort();
        if (server->start(port)) {
            m_serverBtn->setText("停止服务器");
            m_statusLabel->setText(QString("状态: 服务器运行中 (端口 %1)").arg(port));
        } else {
            m_statusLabel->setText("状态: 启动失败，端口可能被占用");
        }
    } else {
        server->stop();
        delete server;
        server = nullptr;
        m_serverBtn->setText("启动服务器");
        m_statusLabel->setText("状态: 服务器已停止");
    }
}

// ============================================================
// 连接按钮：作为客户端连接到聊天服务器
// 讲解：TCP 连接是"三次握手"建立的，Qt 封装了这个过程
//       我们只需要指定服务器 IP 和端口，调用 connectToHost 即可
// ============================================================
void Widget::onConnectBtnClicked()
{
    if (m_connectBtn->text() == "连接服务器") {
        if (m_tcpSocket) {
            m_tcpSocket->disconnectFromHost();
            m_tcpSocket->deleteLater();
        }
        m_tcpSocket = new QTcpSocket(this);

        // 连接信号槽
        connect(m_tcpSocket, &QTcpSocket::readyRead,
                this, &Widget::onTcpReadyRead);
        connect(m_tcpSocket, &QTcpSocket::disconnected,
                this, &Widget::onTcpDisconnected);

        QString ip = m_ipEdit->text();
        quint16 port = m_portEdit->text().toUShort();
        m_tcpSocket->connectToHost(ip, port);
        m_connectBtn->setText("断开连接");
        m_statusLabel->setText(QString("状态: 正在连接 %1:%2...").arg(ip).arg(port));
    } else {
        if (m_tcpSocket) {
            m_tcpSocket->disconnectFromHost();
        }
    }
}

// TCP 收到数据时的处理
void Widget::onTcpReadyRead()
{
    while (m_tcpSocket->canReadLine()) {
        QByteArray line = m_tcpSocket->readLine().trimmed();
        if (!line.isEmpty()) {
            processIncomingMessage(line);
        }
    }
}

// TCP 断开连接时的处理
void Widget::onTcpDisconnected()
{
    m_connectBtn->setText("连接服务器");
    m_statusLabel->setText("状态: 已断开连接");
    appendChatMessage("系统", "与服务器断开连接", false);
}

// ============================================================
// 发送按钮：处理用户发送消息
// 讲解：这是整个程序的核心交互逻辑
//   1. 获取用户输入，显示在聊天窗口
//   2. 通过 TCP 发送给其他客户端（如果已连接服务器）
//   3. 同时触发 AI 功能（对话、翻译、情感分析、智能回复）
//   4. 保存到数据库
// ============================================================
void Widget::onSendClicked()
{
    QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) return;

    m_inputEdit->clear();
    m_username = m_nameEdit->text().trimmed();
    if (m_username.isEmpty()) m_username = "用户";

    // 1. 在聊天窗口显示自己发送的消息
    appendChatMessage(m_username, text, true);

    // 2. 保存到数据库
    saveMessage(m_username, text);

    // 3. 通过 TCP 发送给服务器（如果已连接）
    if (m_tcpSocket && m_tcpSocket->state() == QAbstractSocket::ConnectedState) {
        sendTcpMessage(text);
    }

    // 4. 触发 AI 对话（流式输出）
    sendAiRequest(text);

    // 5. 触发附加 AI 功能
    analyzeSentiment(text);
    translateMessage(text);
    generateSmartReplies(text);
}

// 通过 TCP 发送 JSON 格式的消息
void Widget::sendTcpMessage(const QString &content)
{
    QJsonObject json;
    json["sender"]    = m_username;
    json["content"]   = content;
    json["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact);
    data += "\n";  // 换行符作为消息分隔标记
    m_tcpSocket->write(data);
}

// 处理从 TCP 收到的消息
void Widget::processIncomingMessage(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) return;

    QJsonObject obj = doc.object();
    QString sender  = obj["sender"].toString();
    QString content = obj["content"].toString();

    // 跳过自己发送的消息（服务器会广播给所有人，包括发送者自己）
    if (sender == m_username) return;

    // 显示对方消息
    appendChatMessage(sender, content, false);
    saveMessage(sender, content);
}

// ============================================================
// 消息显示：在聊天区域添加一条消息
// 讲解：累积消息到 m_allMessages，然后用 setHtml() 渲染完整页面
//       setHtml() 能正确渲染表格背景色，而 insertHtml() 不能
// ============================================================
void Widget::appendChatMessage(const QString &sender, const QString &content,
                                bool isMe, const QString &sentiment)
{
    QString html = formatMessageHtml(sender, content, isMe, sentiment);
    m_allMessages.append(html);
    rebuildChatDisplay();
}

// 重建聊天显示区域（用于流式输出时刷新整个聊天记录）
// 使用 setHtml() 渲染完整页面，确保表格背景色正确显示
void Widget::rebuildChatDisplay()
{
    QString bodyContent = m_allMessages.join("\n");
    QString fullHtml =
        "<html><body style='margin:0; padding:8px; background:#f7f8fa; "
        "font-family:\"Microsoft YaHei\",\"Segoe UI\",sans-serif;'>"
        + bodyContent +
        "</body></html>";
    m_chatDisplay->setHtml(fullHtml);
    // 自动滚动到底部
    QScrollBar *sb = m_chatDisplay->verticalScrollBar();
    if (sb) sb->setValue(sb->maximum());
}

// 生成消息气泡的 HTML 代码（使用表格背景色，setHtml() 能正确渲染）
QString Widget::formatMessageHtml(const QString &sender, const QString &content,
                                   bool isMe, const QString &sentiment)
{
    // 情感表情映射
    static const QMap<QString, QString> emojiMap = {
        {"positive", "😊"}, {"negative", "😟"}, {"neutral", ""}
    };
    QString emoji = emojiMap.value(sentiment, "");
    QString time = QTime::currentTime().toString("hh:mm");

    if (sender == "系统") {
        // 系统消息：居中灰色小字
        return QString("<p style='text-align:center;color:#999;font-size:12px;margin:10px 0;'>"
                       "--- %1 ---</p>").arg(content);
    }

    if (isMe) {
        // 自己的消息：靠右，深绿色气泡（微信风格 #07c160）
        return QString(
            "<div style='margin:10px 0;'>"
            "<div style='text-align:right;font-size:12px;color:#999;margin-bottom:4px;'>%1</div>"
            "<table align='right' cellpadding='0' cellspacing='0' style='margin:0;'>"
            "<tr><td style='background:#07c160;padding:10px 14px;'>"
            "<span style='color:white;font-size:15px;'>%2</span>"
            "</td></tr></table>"
            "<div style='text-align:right;font-size:11px;color:#999;margin-top:4px;'>%3</div>"
            "</div>"
        ).arg(sender, content.toHtmlEscaped(), time);
    } else {
        // AI/对方的消息：靠左，白色气泡带边框（微信风格）
        QString renderedContent = markdownToHtml(content);
        return QString(
            "<div style='margin:10px 0;'>"
            "<div style='font-size:12px;color:#07c160;font-weight:bold;margin-bottom:4px;'>%1 %4</div>"
            "<table align='left' cellpadding='0' cellspacing='0' style='margin:0;'>"
            "<tr><td style='background:white;padding:10px 14px;border:1px solid #e0e0e0;'>"
            "<span style='color:#333;font-size:15px;'>%2</span>"
            "</td></tr></table>"
            "<div style='font-size:11px;color:#999;margin-top:4px;'>%3</div>"
            "</div>"
        ).arg(sender, renderedContent, time, emoji);
    }
}

// ============================================================
// AI 对话：发送请求到 DeepSeek API（流式输出）
// 讲解：使用 SSE（Server-Sent Events）流式传输，
//       AI 每生成一个字就推送过来，实现"打字机效果"
//       同时维护对话历史（m_chatHistory），支持多轮连贯对话
// ============================================================
void Widget::sendAiRequest(const QString &message)
{
    if (m_apiKey.isEmpty()) {
        appendChatMessage("AI助手", "请先在 config.ini 中配置 API 密钥！", false);
        return;
    }
    if (m_aiReply) {
        return;  // 上一个请求还没完成，不重复发送
    }

    // 创建 HTTP 请求
    QNetworkRequest *httpReq = new QNetworkRequest(QUrl(m_apiUrl));
    httpReq->setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    httpReq->setRawHeader("Authorization",
                         QByteArray("Bearer ") + m_apiKey.toUtf8());

    // 构建请求体 JSON
    QJsonObject body;
    body["model"]    = m_model;
    body["stream"]   = true;   // 开启流式输出
    body["max_tokens"] = 1024;

    // 添加对话历史（多轮对话上下文）
    QJsonArray messages;
    // 系统提示词：定义 AI 的角色
    QJsonObject sysMsg;
    sysMsg["role"]    = "system";
    sysMsg["content"] = "你是一个友好的智能聊天助手，请用简洁的中文回答问题。";
    messages.append(sysMsg);
    // 加入历史对话（最近10轮，避免超出 token 限制）
    int start = qMax(0, m_chatHistory.size() - 20);
    for (int i = start; i < m_chatHistory.size(); i++) {
        messages.append(m_chatHistory[i]);
    }
    // 当前用户消息
    QJsonObject userMsg;
    userMsg["role"]    = "user";
    userMsg["content"] = message;
    messages.append(userMsg);
    body["messages"] = messages;

    // 更新对话历史
    m_chatHistory.append(userMsg);

    // 发送 POST 请求
    m_aiReply = m_nam->post(*httpReq, QJsonDocument(body).toJson());
    delete httpReq;

    // 连接流式数据的信号槽
    connect(m_aiReply, &QNetworkReply::readyRead,
            this, &Widget::onAiStreamData);
    connect(m_aiReply, &QNetworkReply::finished,
            this, &Widget::onAiStreamFinished);

    // 创建 AI 消息占位符（后续会逐步更新内容，实现打字机效果）
    m_msgCounter++;
    m_aiMsgId = m_msgCounter;
    m_currentAiContent.clear();
    m_aiBuffer.clear();

    QString placeholder = QString(
        "<div style='margin:10px 0;'>"
        "<div style='font-size:12px;color:#07c160;font-weight:bold;margin-bottom:4px;'>AI助手</div>"
        "<table align='left' cellpadding='0' cellspacing='0' style='margin:0;'>"
        "<tr><td style='background:#e8f5e9;padding:10px 14px;border:1px solid #c8e6c9;'>"
        "<span style='color:#2e7d32;font-size:15px;' id='ai-content-%1'>思考中...</span>"
        "</td></tr></table>"
        "</div>"
    ).arg(m_aiMsgId);
    m_allMessages.append(placeholder);
    rebuildChatDisplay();
}

// 流式数据到达时的处理（每收到一小段数据就调用一次）
void Widget::onAiStreamData()
{
    if (!m_aiReply) return;
    m_aiBuffer += m_aiReply->readAll();
    // 按行解析 SSE 数据
    parseSseChunk(m_aiBuffer);
}

// 解析 SSE（Server-Sent Events）格式的流式数据
// 格式：每行 "data: {json}" 或 "data: [DONE]" 表示结束
void Widget::parseSseChunk(const QByteArray &buffer)
{
    // 按换行符分割
    QList<QByteArray> lines = buffer.split('\n');
    QByteArray remaining;

    for (const QByteArray &line : lines) {
        QByteArray trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;

        if (trimmed.startsWith("data: ")) {
            QByteArray data = trimmed.mid(6);  // 去掉 "data: " 前缀

            if (data == "[DONE]") {
                // AI 回复结束
                break;
            }

            // 解析 JSON
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isObject()) continue;

            QJsonObject obj = doc.object();
            QJsonArray choices = obj["choices"].toArray();
            if (choices.isEmpty()) continue;

            // 提取增量内容（delta.content）
            QJsonObject delta = choices[0].toObject()["delta"].toObject();
            QString content = delta["content"].toString();

            if (!content.isEmpty()) {
                m_currentAiContent += content;
                // 打字机效果：将累积的 AI 回复作为一条消息，重建整个聊天显示
                QString aiHtml = formatMessageHtml("AI助手", m_currentAiContent, false);
                // 替换最后一条消息（AI 占位符）为更新后的内容
                if (!m_allMessages.isEmpty()) {
                    m_allMessages.last() = aiHtml;
                }
                rebuildChatDisplay();
            }
        } else {
            // 不完整的数据，保留到下次处理
            remaining = trimmed;
        }
    }

    // 保留未处理完的数据
    if (!remaining.isEmpty()) {
        m_aiBuffer = remaining;
    } else {
        m_aiBuffer.clear();
    }
}

// 流式传输完成后的清理工作
void Widget::onAiStreamFinished()
{
    if (!m_aiReply) return;

    // 将 AI 回复加入对话历史（用于后续多轮对话）
    if (!m_currentAiContent.isEmpty()) {
        QJsonObject aiMsg;
        aiMsg["role"]    = "assistant";
        aiMsg["content"] = m_currentAiContent;
        m_chatHistory.append(aiMsg);
    }

    m_aiReply->deleteLater();
    m_aiReply = nullptr;
    m_aiBuffer.clear();
    m_currentAiContent.clear();
}

// ============================================================
// 情感分析：调用 AI 判断消息的情感倾向
// 讲解：让 AI 分析消息文本，返回 positive/negative/neutral
//       结果用表情图标显示在消息气泡和右侧面板上
// ============================================================
void Widget::analyzeSentiment(const QString &message)
{
    if (m_apiKey.isEmpty()) return;

    QNetworkRequest *httpReq = new QNetworkRequest(QUrl(m_apiUrl));
    httpReq->setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    httpReq->setRawHeader("Authorization",
                         QByteArray("Bearer ") + m_apiKey.toUtf8());

    QJsonObject body;
    body["model"] = m_model;
    body["max_tokens"] = 10;

    QJsonObject msg;
    msg["role"] = "user";
    msg["content"] = QString("分析这条消息的情感，只回复一个词 positive/negative/neutral: \"%1\"")
                     .arg(message);
    QJsonArray messages;
    messages.append(msg);
    body["messages"] = messages;

    QNetworkReply *reply = m_nam->post(*httpReq, QJsonDocument(body).toJson());
    delete httpReq;

    // 使用 lambda 表达式处理异步响应
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QString emotion = doc.object()["choices"].toArray()[0]
                          .toObject()["message"].toObject()["content"]
                          .toString().trimmed().toLower();

        // 更新情感标签
        if (emotion.contains("positive")) {
            m_sentimentLabel->setText("😊 积极 (Positive)");
            m_sentimentLabel->setStyleSheet("color:#4caf50; font-size:16px; padding:5px;");
        } else if (emotion.contains("negative")) {
            m_sentimentLabel->setText("😟 消极 (Negative)");
            m_sentimentLabel->setStyleSheet("color:#f44336; font-size:16px; padding:5px;");
        } else {
            m_sentimentLabel->setText("😐 中性 (Neutral)");
            m_sentimentLabel->setStyleSheet("color:#ff9800; font-size:16px; padding:5px;");
        }
        reply->deleteLater();
    });
}

// ============================================================
// 实时翻译：调用 AI 将中文翻译为英文（或反向）
// 讲解：通过构造翻译提示词，让 AI 充当翻译角色
//       翻译结果显示在右侧面板
// ============================================================
void Widget::translateMessage(const QString &message)
{
    if (m_apiKey.isEmpty()) return;

    QNetworkRequest *httpReq = new QNetworkRequest(QUrl(m_apiUrl));
    httpReq->setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    httpReq->setRawHeader("Authorization",
                         QByteArray("Bearer ") + m_apiKey.toUtf8());

    QJsonObject body;
    body["model"] = m_model;
    body["max_tokens"] = 512;

    QJsonObject msg;
    msg["role"] = "user";
    // 智能判断翻译方向：有中文就翻成英文，否则翻成中文
    bool hasChinese = false;
    for (const QChar &c : message) {
        if (c.unicode() >= 0x4e00 && c.unicode() <= 0x9fff) {
            hasChinese = true;
            break;
        }
    }
    QString targetLang = hasChinese ? "英文" : "中文";
    msg["content"] = QString("将以下文本翻译成%1，只返回翻译结果：\n%2")
                     .arg(targetLang, message);
    QJsonArray messages;
    messages.append(msg);
    body["messages"] = messages;

    QNetworkReply *reply = m_nam->post(*httpReq, QJsonDocument(body).toJson());
    delete httpReq;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QString translation = doc.object()["choices"].toArray()[0]
                              .toObject()["message"].toObject()["content"]
                              .toString().trimmed();
        m_translateDisplay->setPlainText(translation);
        reply->deleteLater();
    });
}

// ============================================================
// 智能回复建议：让 AI 生成 2-3 条回复建议
// 讲解：AI 根据对话上下文，自动生成合适的回复选项
//       用户可以直接点击建议快速回复
// ============================================================
void Widget::generateSmartReplies(const QString &message)
{
    if (m_apiKey.isEmpty()) return;

    m_smartReplyList->clear();

    QNetworkRequest *httpReq = new QNetworkRequest(QUrl(m_apiUrl));
    httpReq->setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    httpReq->setRawHeader("Authorization",
                         QByteArray("Bearer ") + m_apiKey.toUtf8());

    QJsonObject body;
    body["model"] = m_model;
    body["max_tokens"] = 256;

    QJsonObject msg;
    msg["role"] = "user";
    msg["content"] = QString("针对以下消息，生成3条简短的中文回复建议，"
                             "每行一条，不要编号和序号：\n%1").arg(message);
    QJsonArray messages;
    messages.append(msg);
    body["messages"] = messages;

    QNetworkReply *reply = m_nam->post(*httpReq, QJsonDocument(body).toJson());
    delete httpReq;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QString text = doc.object()["choices"].toArray()[0]
                       .toObject()["message"].toObject()["content"].toString();
        // 按行分割，每行是一条建议
        QStringList replies = text.split('\n', Qt::SkipEmptyParts);
        for (const QString &r : replies) {
            QString cleaned = r.trimmed();
            // 去掉可能的编号前缀（如 "1. "）
            if (cleaned.length() > 2 && cleaned[1] == QChar('.')) {
                cleaned = cleaned.mid(2).trimmed();
            }
            if (!cleaned.isEmpty()) {
                m_smartReplyList->addItem(cleaned);
            }
        }
        reply->deleteLater();
    });
}

// ============================================================
// 数据库：保存消息到 SQLite
// 讲解：将每条消息持久化存储，即使关闭程序也不会丢失
// ============================================================
void Widget::saveMessage(const QString &sender, const QString &content,
                          const QString &sentiment)
{
    QSqlQuery query;
    query.prepare("INSERT INTO messages (sender, content, sentiment) "
                  "VALUES (:sender, :content, :sentiment)");
    query.bindValue(":sender", sender);
    query.bindValue(":content", content);
    query.bindValue(":sentiment", sentiment);
    query.exec();
}

// ============================================================
// 事件过滤器：Enter 发送消息，Shift+Enter 换行
// 讲解：拦截输入框的键盘事件，判断按键组合
//       Enter → 触发发送；Shift+Enter → 插入换行符
// ============================================================
bool Widget::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_inputEdit && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (keyEvent->modifiers() & Qt::ShiftModifier) {
                // Shift+Enter：插入换行（默认行为，不拦截）
                return false;
            } else {
                // Enter：发送消息
                onSendClicked();
                return true;  // 拦截事件，不再传递给 QTextEdit
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

// ============================================================
// Markdown 转 HTML：将 AI 回复中的 Markdown 格式转换为 HTML
// 讲解：AI 回复常包含 **粗体**、- 列表、### 标题等 Markdown 语法
//       此函数将其转换为 QTextBrowser 能识别的 HTML 标签
// ============================================================
QString Widget::markdownToHtml(const QString &md)
{
    if (md.isEmpty()) return "";

    QString html;
    QStringList lines = md.split("\n");
    bool inCodeBlock = false;
    bool inList = false;

    for (int i = 0; i < lines.size(); i++) {
        QString line = lines[i];

        // 代码块 ```...```
        if (line.trimmed().startsWith("```")) {
            if (inCodeBlock) {
                html += "</pre></div>";
                inCodeBlock = false;
            } else {
                if (inList) { html += "</ol>"; inList = false; }
                html += "<div style='background:#f0f0f0; border-radius:6px; padding:10px; margin:6px 0; '><pre style='margin:0; font-family:Consolas,monospace; font-size:13px; color:#333;'>";
                inCodeBlock = true;
            }
            continue;
        }

        if (inCodeBlock) {
            html += line.toHtmlEscaped() + "\n";
            continue;
        }

        // 标题 ###
        if (line.startsWith("### ")) {
            if (inList) { html += "</ol>"; inList = false; }
            html += "<h4 style='margin:10px 0 6px 0; color:#333; font-size:15px;'>" + line.mid(4) + "</h4>";
            continue;
        }
        if (line.startsWith("## ")) {
            if (inList) { html += "</ol>"; inList = false; }
            html += "<h3 style='margin:12px 0 6px 0; color:#222; font-size:16px;'>" + line.mid(3) + "</h3>";
            continue;
        }

        // 有序列表 1. 2. 3.
        QRegularExpression orderedListRe("^\\s*\\d+[.、]\\s+(.*)");
        QRegularExpressionMatch orderedMatch = orderedListRe.match(line);
        if (orderedMatch.hasMatch()) {
            if (!inList) { html += "<ol style='margin:6px 0; padding-left:24px;'>"; inList = true; }
            QString itemText = orderedMatch.captured(1);
            // 处理行内格式
            itemText.replace(QRegularExpression("\\*\\*(.+?)\\*\\*"), "<b>\\1</b>");
            itemText.replace(QRegularExpression("\\*(.+?)\\*"), "<i>\\1</i>");
            itemText.replace(QRegularExpression("`(.+?)`"), "<code style='background:#f0f0f0;padding:1px 4px;border-radius:3px;'>\\1</code>");
            html += "<li style='margin:3px 0;'>" + itemText + "</li>";
            continue;
        }

        // 无序列表 - 或 *
        if (line.trimmed().startsWith("- ") || line.trimmed().startsWith("* ")) {
            if (!inList) { html += "<ul style='margin:6px 0; padding-left:24px;'>"; inList = true; }
            QString itemText = line.trimmed().mid(2);
            itemText.replace(QRegularExpression("\\*\\*(.+?)\\*\\*"), "<b>\\1</b>");
            itemText.replace(QRegularExpression("\\*(.+?)\\*"), "<i>\\1</i>");
            itemText.replace(QRegularExpression("`(.+?)`"), "<code style='background:#f0f0f0;padding:1px 4px;border-radius:3px;'>\\1</code>");
            html += "<li style='margin:3px 0;'>" + itemText + "</li>";
            continue;
        }

        // 关闭列表
        if (inList && !line.trimmed().isEmpty()) {
            html += "</ol>";
            inList = false;
        }

        // 空行
        if (line.trimmed().isEmpty()) {
            html += "<br>";
            continue;
        }

        // 普通文本：处理行内 Markdown 格式
        line.replace(QRegularExpression("\\*\\*(.+?)\\*\\*"), "<b>\\1</b>");
        line.replace(QRegularExpression("\\*(.+?)\\*"), "<i>\\1</i>");
        line.replace(QRegularExpression("`(.+?)`"), "<code style='background:#f0f0f0;padding:1px 4px;border-radius:3px;'>\\1</code>");

        html += line + "<br>";
    }

    // 关闭未关闭的标签
    if (inList) html += "</ol>";
    if (inCodeBlock) html += "</pre></div>";

    return html;
}
