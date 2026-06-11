#pragma once

#include <QObject>
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

/*
 * TcpMonitorClient 是电脑端 Qt/QML 客户端的 C++ 后端。
 *
 * 它负责处理所有和服务端通信有关的工作：
 * 1. 连接开发板 TCP 服务端。
 * 2. 接收服务端发送的一行一个 JSON 消息。
 * 3. 解析 server_info、data、pong、error 等消息。
 * 4. 把实时监控数据、设备信息、报警状态暴露给 QML 界面。
 * 5. 向服务端发送 ping、get_info、set_threshold 等命令。
 *
 * QML 只负责界面显示和按钮交互，不直接操作 QTcpSocket。
 * 这样后续如果通信协议变化，只需要主要修改这个类。
 */
class TcpMonitorClient : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /*
     * 以下 Q_PROPERTY 会暴露给 QML。
     * READ 指定 QML 读取时调用的函数。
     * WRITE 指定 QML 修改时调用的函数。
     * NOTIFY 指定属性变化后发出的信号，QML 会自动刷新绑定到这些属性的界面。
     */

    // 目标服务端 IP 地址。Windows 本机调试时可用 127.0.0.1，连接开发板时填写开发板 IP。
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY hostChanged)

    // 目标服务端端口。需要和开发板服务端监听端口一致，默认使用 6000。
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)

    // 当前是否已经建立 TCP 连接。
    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)

    // 当前是否正在连接中，用于界面禁用重复连接按钮。
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectionChanged)

    // 面向界面显示的连接状态文本，例如“未连接”“正在连接”“已连接”。
    Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionChanged)

    // 最近一次错误信息，例如连接失败、JSON 解析失败、服务端返回错误等。
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    // 服务端设备信息，由 server_info 消息更新。
    Q_PROPERTY(QString deviceId READ deviceId NOTIFY deviceInfoChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceInfoChanged)
    Q_PROPERTY(QString devicePlatform READ devicePlatform NOTIFY deviceInfoChanged)
    Q_PROPERTY(int dataIntervalMs READ dataIntervalMs NOTIFY deviceInfoChanged)

    // 实时监控数据，由 data 消息更新。
    Q_PROPERTY(double temperature READ temperature NOTIFY monitorDataChanged)
    Q_PROPERTY(double voltage READ voltage NOTIFY monitorDataChanged)
    Q_PROPERTY(double current READ current NOTIFY monitorDataChanged)
    Q_PROPERTY(double vibration READ vibration NOTIFY monitorDataChanged)
    Q_PROPERTY(QString status READ status NOTIFY monitorDataChanged)
    Q_PROPERTY(QString alarm READ alarm NOTIFY monitorDataChanged)
    Q_PROPERTY(QString lastUpdateText READ lastUpdateText NOTIFY monitorDataChanged)

    // 报警阈值。初始值和服务端默认值一致，连接后会根据 server_info 或 threshold_updated 刷新。
    Q_PROPERTY(double temperatureMax READ temperatureMax NOTIFY thresholdsChanged)
    Q_PROPERTY(double voltageMin READ voltageMin NOTIFY thresholdsChanged)
    Q_PROPERTY(double voltageMax READ voltageMax NOTIFY thresholdsChanged)
    Q_PROPERTY(double vibrationMax READ vibrationMax NOTIFY thresholdsChanged)

    // 历史数据缓存，QML Canvas 使用这些列表绘制简单趋势曲线。
    Q_PROPERTY(QVariantList temperatureHistory READ temperatureHistory NOTIFY historiesChanged)
    Q_PROPERTY(QVariantList voltageHistory READ voltageHistory NOTIFY historiesChanged)
    Q_PROPERTY(QVariantList currentHistory READ currentHistory NOTIFY historiesChanged)
    Q_PROPERTY(QVariantList vibrationHistory READ vibrationHistory NOTIFY historiesChanged)

    // 事件日志列表，QML 使用 ListView 显示连接、报警、错误等记录。
    Q_PROPERTY(QVariantList eventLog READ eventLog NOTIFY eventLogChanged)

public:
    explicit TcpMonitorClient(QObject *parent = nullptr);

    QString host() const;
    void setHost(const QString &host);

    int port() const;
    void setPort(int port);

    bool connected() const;
    bool connecting() const;
    QString connectionState() const;
    QString lastError() const;

    QString deviceId() const;
    QString deviceName() const;
    QString devicePlatform() const;
    int dataIntervalMs() const;

    double temperature() const;
    double voltage() const;
    double current() const;
    double vibration() const;
    QString status() const;
    QString alarm() const;
    QString lastUpdateText() const;

    double temperatureMax() const;
    double voltageMin() const;
    double voltageMax() const;
    double vibrationMax() const;

    QVariantList temperatureHistory() const;
    QVariantList voltageHistory() const;
    QVariantList currentHistory() const;
    QVariantList vibrationHistory() const;
    QVariantList eventLog() const;

    // Q_INVOKABLE 表示这些函数可以直接从 QML 调用，例如按钮点击时调用 connectToServer()。
    Q_INVOKABLE void connectToServer();
    Q_INVOKABLE void disconnectFromServer();
    Q_INVOKABLE void sendPing();
    Q_INVOKABLE void requestInfo();
    Q_INVOKABLE void updateThresholds(double temperatureMax,
                                      double voltageMin,
                                      double voltageMax,
                                      double vibrationMax);
    Q_INVOKABLE void clearLog();

signals:
    void hostChanged();
    void portChanged();
    void connectionChanged();
    void lastErrorChanged();
    void deviceInfoChanged();
    void monitorDataChanged();
    void thresholdsChanged();
    void historiesChanged();
    void eventLogChanged();

private:
    void handleConnected();
    void handleDisconnected();
    void handleError(QAbstractSocket::SocketError socketError);
    void handleReadyRead();
    void processLine(const QByteArray &line);
    void processMessage(const QJsonObject &message);
    void applyServerInfo(const QJsonObject &message);
    void applyMonitorData(const QJsonObject &message);
    void applyThresholds(const QJsonObject &message);
    void sendJson(const QJsonObject &message);
    void appendSample(QVariantList &history, double value);
    void appendLog(const QString &text);
    void setConnectionState(const QString &state);
    QString timestampToText(qint64 timestamp) const;

    QTcpSocket m_socket;
    QByteArray m_receiveBuffer;

    QString m_host = QStringLiteral("127.0.0.1");
    int m_port = 6000;
    QString m_connectionState = QStringLiteral("未连接");
    QString m_lastError;

    QString m_deviceId = QStringLiteral("-");
    QString m_deviceName = QStringLiteral("-");
    QString m_devicePlatform = QStringLiteral("-");
    int m_dataIntervalMs = 0;

    double m_temperature = 0.0;
    double m_voltage = 0.0;
    double m_current = 0.0;
    double m_vibration = 0.0;
    QString m_status = QStringLiteral("offline");
    QString m_alarm = QStringLiteral("none");
    QString m_lastUpdateText = QStringLiteral("-");

    double m_temperatureMax = 80.0;
    double m_voltageMin = 4.7;
    double m_voltageMax = 5.3;
    double m_vibrationMax = 1.0;

    QVariantList m_temperatureHistory;
    QVariantList m_voltageHistory;
    QVariantList m_currentHistory;
    QVariantList m_vibrationHistory;
    QVariantList m_eventLog;

    // true 表示本次断开是用户点击“断开”触发的；false 表示可能是服务端或网络主动断开。
    bool m_userRequestedDisconnect = false;

    // 连接诊断信息：用于判断“刚连上就断开”时，连接持续了多久、断开前有没有收到数据。
    QElapsedTimer m_connectionTimer;
    qint64 m_receivedBytes = 0;
    bool m_loggedFirstPayload = false;

    static constexpr int MaxHistorySamples = 80;
    static constexpr int MaxLogItems = 80;
};
