# STM32MP157 Qt TCP 设备监控与诊断系统

本项目是一个基于 STM32 Linux 与 Qt 的智能设备监控与诊断示例系统。整体采用 TCP 客户端/服务端架构：STM32MP157 开发板运行 TCP 服务端，电脑端运行 Qt/QML 客户端。当前没有外接传感器时，服务端通过模拟数据完成实时监控、阈值诊断和报警推送，后续可以把模拟数据替换为真实传感器采集逻辑。

![系统架构图](docs/images/system-architecture.svg)

![客户端界面示意图](docs/images/client-dashboard-preview.svg)

## 项目结构

```text
.
├── QT_linux_server/          # 开发板端 TCP 服务端
│   ├── CMakeLists.txt
│   └── main.cpp
├── QT_window_server/         # 电脑端 Qt/QML 客户端
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── Main.qml
│   ├── TcpMonitorClient.h
│   └── TcpMonitorClient.cpp
├── qt-linux-server.service   # Linux systemd 开机自启动服务
├── docs/images/              # README 展示图片
├── .gitignore
└── README.md
```

## 功能说明

- 开发板服务端使用 `QTcpServer` 监听 TCP 端口，默认端口为 `6000`。
- 服务端每 1 秒生成一帧模拟设备数据，包括温度、电压、电流、振动和诊断状态。
- 服务端根据阈值判断设备状态，支持 `normal`、`warning`、`fault`。
- 电脑端客户端使用 `QTcpSocket` 连接开发板 IP，实时显示数据、趋势曲线、设备状态、报警信息和事件日志。
- 客户端可以发送心跳、查询设备信息、下发报警阈值。
- 开发板端可通过 `systemd` 配置为开机自启动服务。

## TCP 通信协议

通信采用“一行一个 JSON 对象”的文本协议，每条 JSON 消息以换行符 `\n` 结束。

服务端实时数据示例：

```json
{"type":"data","deviceId":"stm32mp157-demo","temperature":36.5,"voltage":5.02,"current":0.8,"vibration":0.12,"status":"normal","alarm":"none","timestamp":1718000000}
```

客户端心跳请求：

```json
{"type":"ping"}
```

客户端修改阈值：

```json
{"type":"set_threshold","temperatureMax":80,"voltageMin":4.7,"voltageMax":5.3,"vibrationMax":1.0}
```

## 构建说明

### 开发板服务端

服务端工程位于 `QT_linux_server`，依赖 Qt Core 与 Qt Network。工程优先兼容 Qt6，也保留了 Qt5/OpenSTLinux SDK 的兼容配置。

```bash
cd QT_linux_server
cmake -S . -B build
cmake --build build
```

运行：

```bash
./build/QT_linux_server 6000
```

### 电脑端客户端

客户端工程位于 `QT_window_server`，依赖 Qt6 Quick 与 Qt6 Network。

```bash
cd QT_window_server
cmake -S . -B build
cmake --build build
```

运行后在界面中填写开发板 IP 和端口 `6000`，点击连接即可接收实时数据。

## 开机自启动

将服务端程序安装到开发板：

```bash
sudo cp QT_linux_server /usr/local/bin/QT_linux_server
sudo chmod +x /usr/local/bin/QT_linux_server
```

安装 systemd 服务：

```bash
sudo cp qt-linux-server.service /etc/systemd/system/qt-linux-server.service
sudo systemctl daemon-reload
sudo systemctl enable qt-linux-server.service
sudo systemctl start qt-linux-server.service
```

查看运行状态：

```bash
systemctl status qt-linux-server.service
```

## 后续扩展

当前服务端的传感器数据由模拟函数生成。接入真实传感器后，可以保留 TCP 协议、客户端界面和诊断流程，只替换服务端的数据来源，例如读取 UART、I2C、SPI、ADC、`/sys` 或 `/dev` 下的 Linux 设备节点。
