#include "TcpMonitorClient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTimeZone>
#include <QVariantMap>

#include <algorithm>

TcpMonitorClient::TcpMonitorClient(QObject *parent)
    : QObject(parent)
{
    /*
     * QTcpSocket 是 Qt 提供的 TCP 客户端类。
     * 它通过信号通知连接成功、断开、出错和收到数据。
     */
    connect(&m_socket, &QTcpSocket::connected, this, &TcpMonitorClient::handleConnected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &TcpMonitorClient::handleDisconnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &TcpMonitorClient::handleReadyRead);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &TcpMonitorClient::handleError);
}

QString TcpMonitorClient::host() const
{
    return m_host;
}

void TcpMonitorClient::setHost(const QString &host)
{
    const QString trimmedHost = host.trimmed();
    if (m_host == trimmedHost) {
        return;
    }

    m_host = trimmedHost;
    emit hostChanged();
}

int TcpMonitorClient::port() const
{
    return m_port;
}

void TcpMonitorClient::setPort(int port)
{
    /*
     * TCP 端口范围是 1 ~ 65535。
     * 如果界面传入非法端口，这里直接忽略，避免 socket 使用错误配置。
     */
    if (port <= 0 || port > 65535 || m_port == port) {
        return;
    }

    m_port = port;
    emit portChanged();
}

bool TcpMonitorClient::connected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

bool TcpMonitorClient::connecting() const
{
    return m_socket.state() == QAbstractSocket::HostLookupState
           || m_socket.state() == QAbstractSocket::ConnectingState;
}

QString TcpMonitorClient::connectionState() const
{
    return m_connectionState;
}

QString TcpMonitorClient::lastError() const
{
    return m_lastError;
}

QString TcpMonitorClient::deviceId() const
{
    return m_deviceId;
}

QString TcpMonitorClient::deviceName() const
{
    return m_deviceName;
}

QString TcpMonitorClient::devicePlatform() const
{
    return m_devicePlatform;
}

int TcpMonitorClient::dataIntervalMs() const
{
    return m_dataIntervalMs;
}

double TcpMonitorClient::temperature() const
{
    return m_temperature;
}

double TcpMonitorClient::voltage() const
{
    return m_voltage;
}

double TcpMonitorClient::current() const
{
    return m_current;
}

double TcpMonitorClient::vibration() const
{
    return m_vibration;
}

QString TcpMonitorClient::status() const
{
    return m_status;
}

QString TcpMonitorClient::alarm() const
{
    return m_alarm;
}

QString TcpMonitorClient::lastUpdateText() const
{
    return m_lastUpdateText;
}

double TcpMonitorClient::temperatureMax() const
{
    return m_temperatureMax;
}

double TcpMonitorClient::voltageMin() const
{
    return m_voltageMin;
}

double TcpMonitorClient::voltageMax() const
{
    return m_voltageMax;
}

double TcpMonitorClient::vibrationMax() const
{
    return m_vibrationMax;
}

QVariantList TcpMonitorClient::temperatureHistory() const
{
    return m_temperatureHistory;
}

QVariantList TcpMonitorClient::voltageHistory() const
{
    return m_voltageHistory;
}

QVariantList TcpMonitorClient::currentHistory() const
{
    return m_currentHistory;
}

QVariantList TcpMonitorClient::vibrationHistory() const
{
    return m_vibrationHistory;
}

QVariantList TcpMonitorClient::eventLog() const
{
    return m_eventLog;
}

void TcpMonitorClient::connectToServer()
{
    if (connected() || connecting()) {
        return;
    }

    if (m_host.isEmpty()) {
        m_lastError = QStringLiteral("服务端地址不能为空");
        emit lastErrorChanged();
        appendLog(m_lastError);
        return;
    }

    /*
     * 每次重新连接前清空旧的接收缓冲区，避免上一次未完整接收的数据影响新连接。
     */
    m_receiveBuffer.clear();
    m_userRequestedDisconnect = false;
    m_receivedBytes = 0;
    m_loggedFirstPayload = false;
    m_connectionTimer.invalidate();
    m_lastError.clear();
    emit lastErrorChanged();

    setConnectionState(QStringLiteral("正在连接"));
    appendLog(QStringLiteral("正在连接 %1:%2").arg(m_host).arg(m_port));

    /*
     * connectToHost() 是异步调用。
     * 函数返回不代表已经连接成功，真正成功后会触发 connected 信号。
     */
    m_socket.connectToHost(m_host, static_cast<quint16>(m_port));
    emit connectionChanged();
}

void TcpMonitorClient::disconnectFromServer()
{
    if (m_socket.state() == QAbstractSocket::UnconnectedState) {
        return;
    }

    appendLog(QStringLiteral("主动断开连接"));
    m_userRequestedDisconnect = true;
    m_socket.disconnectFromHost();
}

void TcpMonitorClient::sendPing()
{
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("ping"));
    sendJson(message);
}

void TcpMonitorClient::requestInfo()
{
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("get_info"));
    sendJson(message);
}

void TcpMonitorClient::updateThresholds(double temperatureMax,
                                        double voltageMin,
                                        double voltageMax,
                                        double vibrationMax)
{
    /*
     * 这里不直接修改本地阈值，而是先发送给服务端。
     * 服务端确认后会返回 threshold_updated，客户端再按服务端返回值刷新界面。
     */
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("set_threshold"));
    message.insert(QStringLiteral("temperatureMax"), temperatureMax);
    message.insert(QStringLiteral("voltageMin"), voltageMin);
    message.insert(QStringLiteral("voltageMax"), voltageMax);
    message.insert(QStringLiteral("vibrationMax"), vibrationMax);
    sendJson(message);
}

void TcpMonitorClient::clearLog()
{
    m_eventLog.clear();
    emit eventLogChanged();
}

void TcpMonitorClient::handleConnected()
{
    m_connectionTimer.start();
    appendLog(QStringLiteral("连接成功，本地端口 %1，等待服务端推送数据").arg(m_socket.localPort()));

    setConnectionState(QStringLiteral("已连接"));
    appendLog(QStringLiteral("连接成功"));

    /*
     * 连接成功后主动查询一次服务端信息。
     * 即使服务端在连接时已经主动发送 server_info，这里再请求一次也不会有副作用。
     */
    /*
     * 不在连接成功后自动发送 get_info。
     *
     * 如果开发板服务端只负责周期性推送数据，或者没有实现 get_info 命令，
     * 客户端一连接就主动发送命令可能会被服务端当成非法数据，进而主动断开。
     * 需要查询服务端信息时，可以在界面上手动点击“刷新”按钮。
     */
}

void TcpMonitorClient::handleDisconnected()
{
    setConnectionState(QStringLiteral("未连接"));
    appendLog(QStringLiteral("连接已断开"));

    /*
     * 断开连接后把设备状态改为 offline，界面会立即显示离线。
     */
    if (!m_userRequestedDisconnect && m_socket.error() == QAbstractSocket::RemoteHostClosedError) {
        appendLog(QStringLiteral("服务端主动关闭连接，请检查服务端是否支持客户端命令或是否只允许一个客户端连接"));
    }

    const qint64 aliveMs = m_connectionTimer.isValid() ? m_connectionTimer.elapsed() : 0;
    appendLog(QStringLiteral("断开诊断：持续 %1 ms，收到 %2 字节，socketError=%3")
                  .arg(aliveMs)
                  .arg(m_receivedBytes)
                  .arg(static_cast<int>(m_socket.error())));

    m_userRequestedDisconnect = false;

    m_status = QStringLiteral("offline");
    m_alarm = QStringLiteral("none");
    m_lastUpdateText = QStringLiteral("-");
    emit monitorDataChanged();
}

void TcpMonitorClient::handleError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError)

    m_lastError = m_socket.errorString();
    emit lastErrorChanged();

    setConnectionState(QStringLiteral("连接错误"));
    appendLog(QStringLiteral("连接错误：%1").arg(m_lastError));
}

void TcpMonitorClient::handleReadyRead()
{
    /*
     * TCP 是流式协议，一次 readyRead() 可能出现：
     * 1. 刚好一条完整 JSON。
     * 2. 半条 JSON。
     * 3. 多条 JSON 粘在一起。
     *
     * 服务端协议是“一行一个 JSON”，所以这里把数据追加到缓冲区，
     * 然后按 '\n' 循环切出完整消息。
     */
    const QByteArray chunk = m_socket.readAll();
    m_receivedBytes += chunk.size();

    if (!m_loggedFirstPayload) {
        const qsizetype previewSize = std::min<qsizetype>(chunk.size(), 120);
        appendLog(QStringLiteral("收到服务端数据 %1 字节，开头：%2")
                      .arg(chunk.size())
                      .arg(QString::fromUtf8(chunk.left(previewSize)).simplified()));
        m_loggedFirstPayload = true;
    }

    m_receiveBuffer.append(chunk);

    int lineEnd = -1;
    while ((lineEnd = m_receiveBuffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_receiveBuffer.left(lineEnd).trimmed();
        m_receiveBuffer.remove(0, lineEnd + 1);

        if (!line.isEmpty()) {
            processLine(line);
        }
    }
}

void TcpMonitorClient::processLine(const QByteArray &line)
{
    /*
     * 将一行文本解析为 JSON 对象。
     * 如果服务端发来的不是合法 JSON，这里记录错误，不让界面崩溃。
     */
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(line, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        m_lastError = QStringLiteral("收到无效 JSON：%1").arg(QString::fromUtf8(line));
        emit lastErrorChanged();
        appendLog(m_lastError);
        return;
    }

    processMessage(document.object());
}

void TcpMonitorClient::processMessage(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("server_info")) {
        applyServerInfo(message);
        return;
    }

    if (type == QStringLiteral("data")) {
        applyMonitorData(message);
        return;
    }

    if (type == QStringLiteral("threshold_updated")) {
        applyThresholds(message);
        appendLog(QStringLiteral("阈值更新成功"));
        return;
    }

    if (type == QStringLiteral("pong")) {
        appendLog(QStringLiteral("收到心跳响应 pong"));
        return;
    }

    if (type == QStringLiteral("error")) {
        m_lastError = message.value(QStringLiteral("reason")).toString(QStringLiteral("未知错误"));
        emit lastErrorChanged();
        appendLog(QStringLiteral("服务端错误：%1").arg(m_lastError));
        return;
    }

    appendLog(QStringLiteral("收到未知消息类型：%1").arg(type));
}

void TcpMonitorClient::applyServerInfo(const QJsonObject &message)
{
    /*
     * server_info 用于初始化界面上的设备信息和服务端当前阈值。
     */
    m_deviceName = message.value(QStringLiteral("name")).toString(QStringLiteral("-"));
    m_deviceId = message.value(QStringLiteral("deviceId")).toString(QStringLiteral("-"));
    m_devicePlatform = message.value(QStringLiteral("platform")).toString(QStringLiteral("-"));
    m_dataIntervalMs = message.value(QStringLiteral("dataIntervalMs")).toInt(0);
    emit deviceInfoChanged();

    applyThresholds(message);
    appendLog(QStringLiteral("收到设备信息：%1").arg(m_deviceId));
}

void TcpMonitorClient::applyMonitorData(const QJsonObject &message)
{
    /*
     * data 是服务端周期性发送的实时监控数据。
     * 这里更新当前值，同时把数值追加到历史数组，供 QML 绘制趋势曲线。
     */
    m_temperature = message.value(QStringLiteral("temperature")).toDouble(m_temperature);
    m_voltage = message.value(QStringLiteral("voltage")).toDouble(m_voltage);
    m_current = message.value(QStringLiteral("current")).toDouble(m_current);
    m_vibration = message.value(QStringLiteral("vibration")).toDouble(m_vibration);
    m_status = message.value(QStringLiteral("status")).toString(m_status);
    m_alarm = message.value(QStringLiteral("alarm")).toString(m_alarm);
    m_lastUpdateText = timestampToText(message.value(QStringLiteral("timestamp")).toInteger());

    appendSample(m_temperatureHistory, m_temperature);
    appendSample(m_voltageHistory, m_voltage);
    appendSample(m_currentHistory, m_current);
    appendSample(m_vibrationHistory, m_vibration);

    emit monitorDataChanged();
    emit historiesChanged();

    if (m_status != QStringLiteral("normal")) {
        appendLog(QStringLiteral("报警：%1，状态：%2").arg(m_alarm, m_status));
    }
}

void TcpMonitorClient::applyThresholds(const QJsonObject &message)
{
    /*
     * 服务端可能通过 server_info 或 threshold_updated 返回阈值。
     * 未包含的字段保持原值。
     */
    if (message.contains(QStringLiteral("temperatureMax"))) {
        m_temperatureMax = message.value(QStringLiteral("temperatureMax")).toDouble(m_temperatureMax);
    }

    if (message.contains(QStringLiteral("voltageMin"))) {
        m_voltageMin = message.value(QStringLiteral("voltageMin")).toDouble(m_voltageMin);
    }

    if (message.contains(QStringLiteral("voltageMax"))) {
        m_voltageMax = message.value(QStringLiteral("voltageMax")).toDouble(m_voltageMax);
    }

    if (message.contains(QStringLiteral("vibrationMax"))) {
        m_vibrationMax = message.value(QStringLiteral("vibrationMax")).toDouble(m_vibrationMax);
    }

    emit thresholdsChanged();
}

void TcpMonitorClient::sendJson(const QJsonObject &message)
{
    if (!connected()) {
        m_lastError = QStringLiteral("未连接服务端，无法发送命令");
        emit lastErrorChanged();
        appendLog(m_lastError);
        return;
    }

    /*
     * 服务端协议要求“一行一个 JSON”。
     * 因此发送 compact JSON 后追加一个换行符作为消息边界。
     */
    m_socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact));
    m_socket.write("\n");
    m_socket.flush();
}

void TcpMonitorClient::appendSample(QVariantList &history, double value)
{
    history.append(value);

    /*
     * 只保留最近 MaxHistorySamples 个采样点，避免长时间运行后内存持续增长。
     */
    while (history.size() > MaxHistorySamples) {
        history.removeAt(0);
    }
}

void TcpMonitorClient::appendLog(const QString &text)
{
    QVariantMap item;
    item.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));
    item.insert(QStringLiteral("text"), text);

    /*
     * 新日志插入到最前面，界面上最新事件显示在顶部。
     */
    m_eventLog.prepend(item);
    while (m_eventLog.size() > MaxLogItems) {
        m_eventLog.removeLast();
    }

    emit eventLogChanged();
}

void TcpMonitorClient::setConnectionState(const QString &state)
{
    if (m_connectionState == state) {
        emit connectionChanged();
        return;
    }

    m_connectionState = state;
    emit connectionChanged();
}

QString TcpMonitorClient::timestampToText(qint64 timestamp) const
{
    if (timestamp <= 0) {
        return QStringLiteral("-");
    }

    /*
     * 服务端发送 UTC 秒级时间戳。
     * 客户端显示时转换为本地时间，适合 Windows 桌面端查看。
     */
    return QDateTime::fromSecsSinceEpoch(timestamp, QTimeZone::UTC)
        .toLocalTime()
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}
