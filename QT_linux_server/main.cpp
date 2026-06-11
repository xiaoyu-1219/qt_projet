#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include <utility>

/*
 * MonitorServer 是整个服务端程序的核心类。
 *
 * 当前版本运行在 Windows 上，方便先在电脑上调试 TCP 通信流程。
 * 后续移植到 STM32MP157 开发板时，主要代码逻辑可以继续使用：
 * 1. 使用 QTcpServer 监听端口，等待 PC 客户端连接。
 * 2. 使用 QTimer 定时产生或读取监控数据。
 * 3. 将数据封装成 JSON，并通过 TCP 发送给客户端。
 * 4. 接收客户端命令，例如心跳检测、查询服务端信息、修改报警阈值。
 *
 * 当前没有真实传感器，所以 makeMockMonitorData() 会生成模拟数据。
 * 等接上传感器以后，可以只替换 makeMockMonitorData() 内的数据来源，
 * 上层 TCP 通信、JSON 协议和客户端显示逻辑都不需要大改。
 */
class MonitorServer : public QObject
{
public:
    explicit MonitorServer(QObject *parent = nullptr)
        : QObject(parent)
    {
        /*
         * QTcpServer::newConnection 信号表示有新的 TCP 客户端连接进来。
         * 这里绑定到 handleNewConnection()，统一完成客户端登记、信号连接、
         * 初始信息下发等工作。
         */
        connect(&m_server, &QTcpServer::newConnection, this, &MonitorServer::handleNewConnection);

        /*
         * m_dataTimer 是数据采集/发送定时器。
         * 每次 timeout 都调用 broadcastMonitorData()，生成一帧监控数据并广播给所有客户端。
         */
        connect(&m_dataTimer, &QTimer::timeout, this, &MonitorServer::broadcastMonitorData);

        // 采样周期设置为 1000ms，也就是每秒向客户端发送一次数据。
        m_dataTimer.setInterval(1000);
    }

    /*
     * 启动 TCP 服务端。
     *
     * port: 监听端口，默认在 main() 中设置为 6000。
     * QHostAddress::AnyIPv4 表示监听本机所有 IPv4 网卡地址：
     * - 本机测试时可以使用 127.0.0.1:6000
     * - 局域网测试时客户端可以使用服务端电脑的局域网 IP
     * - 移植到开发板后，客户端使用开发板的 IP 地址连接
     */
    bool start(quint16 port)
    {
        if (!m_server.listen(QHostAddress::AnyIPv4, port)) {
            qCritical().noquote() << QStringLiteral("TCP server start failed: %1")
                                         .arg(m_server.errorString());
            return false;
        }

        // 端口监听成功后再启动定时器，开始周期性产生和发送监控数据。
        m_dataTimer.start();
        qInfo().noquote() << QStringLiteral("Monitor TCP server started.");
        qInfo().noquote() << QStringLiteral("Listen address: 0.0.0.0:%1").arg(port);
        qInfo().noquote() << QStringLiteral("Protocol: one JSON object per line.");
        return true;
    }

private:
    /*
     * 一帧设备监控数据。
     *
     * 这里先定义温度、电压、电流、振动四个常见量，方便演示“智能设备监控与诊断”。
     * 后续如果接入真实传感器，可以继续扩展字段，例如转速、压力、湿度、设备模式等。
     */
    struct MonitorData
    {
        double temperature = 0.0;
        double voltage = 0.0;
        double current = 0.0;
        double vibration = 0.0;
        QString status;
        QString alarm;
    };

    /*
     * 处理所有新连接进来的客户端。
     *
     * QTcpServer 允许同时有多个客户端排队等待处理，所以这里用 while 循环把
     * hasPendingConnections() 中的连接全部取出来。
     */
    void handleNewConnection()
    {
        while (m_server.hasPendingConnections()) {
            QTcpSocket *socket = m_server.nextPendingConnection();

            /*
             * 保存客户端 socket 指针。
             * 后续 broadcastMonitorData() 会遍历 m_clients，把实时数据发给每个在线客户端。
             */
            m_clients.append(socket);

            /*
             * TCP 是字节流，不保证一次 readyRead() 刚好收到一条完整 JSON。
             * 所以给每个客户端准备一个接收缓冲区，用换行符 '\n' 作为消息边界。
             */
            m_receiveBuffers.insert(socket, QByteArray());

            qInfo().noquote() << QStringLiteral("Client connected: %1:%2")
                                     .arg(socket->peerAddress().toString())
                                     .arg(socket->peerPort());

            // 客户端发来数据时，进入 handleClientData() 解析命令。
            connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
                handleClientData(socket);
            });

            /*
             * 客户端断开后要从列表和缓冲区中移除，并 deleteLater() 释放 socket。
             * deleteLater() 会等 Qt 事件循环安全时机再删除对象，适合在信号回调里使用。
             */
            connect(socket, &QTcpSocket::errorOccurred, this, [socket](QAbstractSocket::SocketError) {
                qWarning().noquote() << QStringLiteral("Client socket error: %1:%2, %3")
                                             .arg(socket->peerAddress().toString())
                                             .arg(socket->peerPort())
                                             .arg(socket->errorString());
            });

            connect(socket, &QTcpSocket::disconnected, this, [this, socket]() {
                qInfo().noquote() << QStringLiteral("Client disconnected: %1:%2")
                                         .arg(socket->peerAddress().toString())
                                         .arg(socket->peerPort());
                m_clients.removeAll(socket);
                m_receiveBuffers.remove(socket);
                socket->deleteLater();
            });

            /*
             * 客户端刚连上时先发送一条 server_info。
             * 这样客户端可以立刻知道设备编号、采样周期、默认阈值等信息。
             */
            sendJson(socket, makeServerInfoMessage());
        }
    }

    /*
     * 读取并解析某个客户端发来的数据。
     *
     * 本项目的 TCP 协议采用“一行一个 JSON 对象”的格式：
     *   {"type":"ping"}\n
     *   {"type":"set_threshold","temperatureMax":75}\n
     *
     * 使用换行符作为消息结束标志，优点是简单、容易用网络调试工具测试。
     */
    void handleClientData(QTcpSocket *socket)
    {
        QByteArray &buffer = m_receiveBuffers[socket];
        buffer.append(socket->readAll());

        int lineEnd = -1;
        while ((lineEnd = buffer.indexOf('\n')) >= 0) {
            // 取出一整行 JSON，再从缓冲区删除这部分数据。
            const QByteArray line = buffer.left(lineEnd).trimmed();
            buffer.remove(0, lineEnd + 1);

            if (line.isEmpty()) {
                continue;
            }

            // 将收到的文本解析为 JSON 对象；解析失败则返回错误消息。
            qInfo().noquote() << QStringLiteral("Client message: %1").arg(QString::fromUtf8(line));

            QJsonParseError error;
            const QJsonDocument document = QJsonDocument::fromJson(line, &error);
            if (error.error != QJsonParseError::NoError || !document.isObject()) {
                sendError(socket, QStringLiteral("invalid_json"));
                continue;
            }

            // JSON 格式正确后，根据 type 字段执行具体命令。
            processClientCommand(socket, document.object());
        }
    }

    /*
     * 根据客户端命令 type 字段执行不同操作。
     *
     * 当前支持的命令：
     * 1. ping          心跳检测，服务端回复 pong
     * 2. get_info      查询服务端信息
     * 3. set_threshold 修改报警阈值
     */
    void processClientCommand(QTcpSocket *socket, const QJsonObject &message)
    {
        const QString type = message.value(QStringLiteral("type")).toString();

        if (type == QStringLiteral("ping") || type == QStringLiteral("heartbeat")) {
            QJsonObject response;
            response.insert(QStringLiteral("type"), QStringLiteral("pong"));
            response.insert(QStringLiteral("timestamp"), currentTimestamp());
            sendJson(socket, response);
            qInfo().noquote() << QStringLiteral("Command handled: %1 -> pong").arg(type);
            return;
        }

        if (type == QStringLiteral("get_info")
            || type == QStringLiteral("refresh")
            || type == QStringLiteral("server_info")) {
            sendJson(socket, makeServerInfoMessage());
            qInfo().noquote() << QStringLiteral("Command handled: %1 -> server_info").arg(type);
            return;
        }

        if (type == QStringLiteral("set_threshold")
            || type == QStringLiteral("setThreshold")
            || type == QStringLiteral("update_thresholds")) {
            // 先更新服务端内部阈值，再把更新后的阈值回传给客户端确认。
            updateThresholds(message);

            QJsonObject response;
            response.insert(QStringLiteral("type"), QStringLiteral("threshold_updated"));
            response.insert(QStringLiteral("temperatureMax"), m_temperatureMax);
            response.insert(QStringLiteral("voltageMin"), m_voltageMin);
            response.insert(QStringLiteral("voltageMax"), m_voltageMax);
            response.insert(QStringLiteral("vibrationMax"), m_vibrationMax);
            response.insert(QStringLiteral("timestamp"), currentTimestamp());
            sendJson(socket, response);
            qInfo().noquote() << QStringLiteral("Command handled: %1 -> threshold_updated").arg(type);
            return;
        }

        qWarning().noquote() << QStringLiteral("Unknown client command: %1").arg(type);
        sendError(socket, QStringLiteral("unknown_command"));
    }

    /*
     * 根据客户端传入的 JSON 更新报警阈值。
     *
     * 示例：
     *   {"type":"set_threshold","temperatureMax":75,"vibrationMax":0.8}
     *
     * 客户端可以只传需要修改的字段，未传入的字段保持原值。
     */
    void updateThresholds(const QJsonObject &message)
    {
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

        qInfo().noquote() << QStringLiteral("Threshold updated: temperatureMax=%1, voltageMin=%2, voltageMax=%3, vibrationMax=%4")
                                 .arg(m_temperatureMax)
                                 .arg(m_voltageMin)
                                 .arg(m_voltageMax)
                                 .arg(m_vibrationMax);
    }

    /*
     * 生成一帧监控数据，并广播给所有已连接客户端。
     *
     * 注意：当前版本即使没有客户端连接，也会按 1 秒周期生成数据并在控制台打印。
     * 这样方便调试服务端是否正常运行。后续如果想降低资源占用，也可以改成
     * 只有 m_clients 非空时才采集和发送。
     */
    void broadcastMonitorData()
    {
        const MonitorData data = makeMockMonitorData();

        /*
         * 发送给客户端的实时数据 JSON。
         *
         * type       : 消息类型，data 表示实时监控数据
         * deviceId   : 设备编号，后续可以改成开发板序列号或配置文件中的设备 ID
         * status     : 诊断状态，normal/warning/fault
         * alarm      : 报警原因，none/temperature_high/voltage_abnormal/vibration_high
         * timestamp  : UTC 秒级时间戳，客户端可用于绘制历史曲线
         */
        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("data"));
        message.insert(QStringLiteral("deviceId"), QStringLiteral("stm32mp157-demo"));
        message.insert(QStringLiteral("temperature"), data.temperature);
        message.insert(QStringLiteral("voltage"), data.voltage);
        message.insert(QStringLiteral("current"), data.current);
        message.insert(QStringLiteral("vibration"), data.vibration);
        message.insert(QStringLiteral("status"), data.status);
        message.insert(QStringLiteral("alarm"), data.alarm);
        message.insert(QStringLiteral("timestamp"), currentTimestamp());

        // 广播给所有在线客户端；断开的客户端会在 disconnected 回调中移除。
        for (QTcpSocket *client : std::as_const(m_clients)) {
            sendJson(client, message);
        }

        qInfo().noquote() << QStringLiteral("Data: temp=%1 C, voltage=%2 V, current=%3 A, vibration=%4, status=%5, clients=%6")
                                 .arg(data.temperature, 0, 'f', 1)
                                 .arg(data.voltage, 0, 'f', 2)
                                 .arg(data.current, 0, 'f', 2)
                                 .arg(data.vibration, 0, 'f', 2)
                                 .arg(data.status)
                                 .arg(m_clients.count());
    }

    /*
     * 生成模拟监控数据，并进行简单诊断。
     *
     * 当前没有真实传感器，所以这里使用随机数模拟设备运行状态：
     * - temperature: 35.0 ~ 54.9 摄氏度
     * - voltage    : 4.80 ~ 5.39 伏
     * - current    : 0.50 ~ 1.29 安
     * - vibration  : 0.00 ~ 1.19
     *
     * 每 20 帧会故意制造一次温度和振动异常，方便客户端测试报警显示。
     *
     * 后续接真实传感器时，可以把这里替换为：
     * - 读取串口数据
     * - 读取 I2C/SPI 传感器驱动
     * - 读取 /sys 或 /dev 下的 Linux 设备节点
     */
    MonitorData makeMockMonitorData()
    {
        m_sampleIndex++;

        MonitorData data;
        data.temperature = 35.0 + QRandomGenerator::global()->bounded(200) / 10.0;
        data.voltage = 4.8 + QRandomGenerator::global()->bounded(60) / 100.0;
        data.current = 0.5 + QRandomGenerator::global()->bounded(80) / 100.0;
        data.vibration = QRandomGenerator::global()->bounded(120) / 100.0;

        // 周期性制造异常数据，便于测试客户端报警逻辑。
        if (m_sampleIndex % 20 == 0) {
            data.temperature = m_temperatureMax + 5.0;
            data.vibration = m_vibrationMax + 0.3;
        }

        // 默认状态为正常，下面根据阈值判断是否改为 warning 或 fault。
        data.status = QStringLiteral("normal");
        data.alarm = QStringLiteral("none");

        /*
         * 简单阈值诊断规则：
         * 1. 温度超过上限：认为是 fault，优先级最高。
         * 2. 电压低于下限或高于上限：认为是 warning。
         * 3. 振动超过上限：认为是 warning。
         *
         * 后续可以把这里扩展为更复杂的诊断算法，例如连续多次超限才报警、
         * 趋势分析、平均值滤波、故障码映射等。
         */
        if (data.temperature > m_temperatureMax) {
            data.status = QStringLiteral("fault");
            data.alarm = QStringLiteral("temperature_high");
        } else if (data.voltage < m_voltageMin || data.voltage > m_voltageMax) {
            data.status = QStringLiteral("warning");
            data.alarm = QStringLiteral("voltage_abnormal");
        } else if (data.vibration > m_vibrationMax) {
            data.status = QStringLiteral("warning");
            data.alarm = QStringLiteral("vibration_high");
        }

        return data;
    }

    /*
     * 生成服务端基础信息。
     *
     * 这条消息在客户端刚连接时发送，也可以通过 get_info 命令主动查询。
     * 客户端可以用这些字段初始化界面，例如显示设备编号、采样周期、阈值设置。
     */
    QJsonObject makeServerInfoMessage() const
    {
        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("server_info"));
        message.insert(QStringLiteral("name"), QStringLiteral("QT_linux_server"));
        message.insert(QStringLiteral("deviceId"), QStringLiteral("stm32mp157-demo"));
        message.insert(QStringLiteral("platform"), QStringLiteral("windows-debug"));
        message.insert(QStringLiteral("dataIntervalMs"), m_dataTimer.interval());
        message.insert(QStringLiteral("temperatureMax"), m_temperatureMax);
        message.insert(QStringLiteral("voltageMin"), m_voltageMin);
        message.insert(QStringLiteral("voltageMax"), m_voltageMax);
        message.insert(QStringLiteral("vibrationMax"), m_vibrationMax);
        message.insert(QStringLiteral("timestamp"), currentTimestamp());
        return message;
    }

    /*
     * 将 JSON 对象发送给指定客户端。
     *
     * QJsonDocument::Compact 会生成无换行的紧凑 JSON 文本。
     * 最后手动追加 '\n'，作为“一行一个 JSON 消息”的边界。
     */
    void sendJson(QTcpSocket *socket, const QJsonObject &message)
    {
        if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
            return;
        }

        socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact));
        socket->write("\n");
        socket->flush();
    }

    // 统一错误响应格式，方便客户端按 type == "error" 处理异常情况。
    void sendError(QTcpSocket *socket, const QString &reason)
    {
        QJsonObject response;
        response.insert(QStringLiteral("type"), QStringLiteral("error"));
        response.insert(QStringLiteral("reason"), reason);
        response.insert(QStringLiteral("timestamp"), currentTimestamp());
        sendJson(socket, response);
    }

    // 返回 UTC 秒级时间戳，避免不同设备时区设置不一致造成客户端显示混乱。
    qint64 currentTimestamp() const
    {
        return QDateTime::currentDateTimeUtc().toSecsSinceEpoch();
    }

    // Qt TCP 服务端对象，负责监听端口和产生新连接。
    QTcpServer m_server;

    // 定时器，负责按固定周期触发数据采集和广播。
    QTimer m_dataTimer;

    // 当前在线客户端列表，一个 QTcpSocket 对应一个 TCP 连接。
    QList<QTcpSocket *> m_clients;

    // 每个客户端对应一个接收缓冲区，用于处理 TCP 粘包/半包问题。
    QHash<QTcpSocket *, QByteArray> m_receiveBuffers;

    // 模拟数据帧计数，用于周期性制造测试报警。
    int m_sampleIndex = 0;

    // 默认报警阈值；客户端可以通过 set_threshold 命令在线修改。
    double m_temperatureMax = 80.0;
    double m_voltageMin = 4.7;
    double m_voltageMax = 5.3;
    double m_vibrationMax = 1.0;
};

int main(int argc, char *argv[])
{
    /*
     * QCoreApplication 是无界面 Qt 控制台程序的应用对象。
     * 这里不使用 QApplication，因为服务端不需要窗口界面。
     * 在开发板上运行时，这种控制台/后台服务形式更适合配合 systemd 开机自启动。
     */
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("QT_linux_server"));

    /*
     * 默认监听端口为 6000。
     * 也可以在命令行指定端口，例如：
     *   QT_linux_server.exe 7000
     */
    quint16 port = 6000;
    const QStringList arguments = QCoreApplication::arguments();
    if (arguments.size() >= 2) {
        bool ok = false;
        const int inputPort = arguments.at(1).toInt(&ok);
        if (ok && inputPort > 0 && inputPort <= 65535) {
            port = static_cast<quint16>(inputPort);
        } else {
            qWarning().noquote() << QStringLiteral("Invalid port argument, use default port 6000.");
        }
    }

    // 创建并启动监控服务端。如果端口被占用或监听失败，程序返回 1。
    MonitorServer server;
    if (!server.start(port)) {
        return 1;
    }

    /*
     * 进入 Qt 事件循环。
     * TCP 新连接、客户端数据到达、定时器 timeout 等事件都依赖这个事件循环驱动。
     */
    return QCoreApplication::exec();
}
