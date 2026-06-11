import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QT_window_server

Window {
    id: root

    TcpMonitorClient {
        id: monitorClient
    }

    /*
     * C++ 后端对象。
     * TcpMonitorClient 已通过 QML_ELEMENT 注册到当前 QML 模块，
     * 因此这里可以像普通 QML 组件一样直接创建。
     */
    width: 1180
    height: 760
    minimumWidth: 980
    minimumHeight: 660
    visible: true
    color: "#f4f7fb"
    title: qsTr("智能设备监控客户端")

    /*
     * 下面几个函数只负责把后端状态转换成界面可读的文字和颜色。
     * 诊断判断仍然在服务端完成，客户端只做显示。
     */
    function statusColor(status) {
        if (status === "normal")
            return "#168a4a"
        if (status === "warning")
            return "#b7791f"
        if (status === "fault")
            return "#c53030"
        return "#697386"
    }

    function statusText(status) {
        if (status === "normal")
            return "正常"
        if (status === "warning")
            return "预警"
        if (status === "fault")
            return "故障"
        return "离线"
    }

    function alarmText(alarm) {
        if (alarm === "none")
            return "无报警"
        if (alarm === "temperature_high")
            return "温度过高"
        if (alarm === "voltage_abnormal")
            return "电压异常"
        if (alarm === "vibration_high")
            return "振动过高"
        return alarm
    }

    function numberText(value, digits) {
        return Number(value).toFixed(digits)
    }

    function safeNumber(text, fallback) {
        var value = Number(text)
        return isNaN(value) ? fallback : value
    }

    /*
     * 指标卡片组件。
     * 用于显示温度、电压、电流、振动四个实时数据。
     */
    component MetricTile: Rectangle {
        id: metricTile

        property string title: ""
        property string value: "0"
        property string unit: ""
        property string subtitle: ""
        property color accent: "#2563eb"

        Layout.fillWidth: true
        Layout.minimumWidth: 150
        Layout.preferredHeight: 126
        radius: 8
        color: "#ffffff"
        border.color: "#dbe4ef"
        border.width: 1

        Rectangle {
            width: 4
            radius: 2
            color: metricTile.accent
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 8

            Text {
                text: metricTile.title
                color: "#526070"
                font.pixelSize: 14
                elide: Text.ElideRight
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: metricTile.value
                    color: "#152033"
                    /*
                     * 卡片宽度变小时降低数字字号，避免数值和单位在窄窗口里挤压重叠。
                     */
                    font.pixelSize: metricTile.width < 170 ? 26 : 32
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Text {
                    text: metricTile.unit
                    color: "#6b7787"
                    font.pixelSize: 14
                    Layout.alignment: Qt.AlignBottom
                }
            }

            Text {
                text: metricTile.subtitle
                color: "#697386"
                font.pixelSize: 12
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    /*
     * 趋势曲线组件。
     * Qt Quick 空项目通常没有额外图表库，所以这里使用 Canvas 绘制轻量折线图。
     */
    component TrendChart: Rectangle {
        id: chartRoot

        property string title: ""
        property var samples: []
        property color lineColor: "#2563eb"
        property real minimumValue: 0
        property real maximumValue: 100
        property string unit: ""

        Layout.fillWidth: true
        Layout.minimumWidth: 240
        Layout.preferredHeight: 178
        radius: 8
        color: "#ffffff"
        border.color: "#dbe4ef"
        border.width: 1

        onSamplesChanged: chartCanvas.requestPaint()

        Text {
            id: chartTitle
            text: chartRoot.title
            anchors.left: parent.left
            anchors.right: chartValue.left
            anchors.top: parent.top
            anchors.margins: 14
            anchors.rightMargin: 8
            color: "#283548"
            font.pixelSize: 14
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }

        Text {
            id: chartValue
            text: chartRoot.samples.length > 0
                  ? Number(chartRoot.samples[chartRoot.samples.length - 1]).toFixed(2) + " " + chartRoot.unit
                  : "- " + chartRoot.unit
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            color: chartRoot.lineColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
            width: Math.min(76, Math.max(26, chartRoot.width * 0.34))
        }

        Canvas {
            id: chartCanvas
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: chartTitle.bottom
            anchors.bottom: parent.bottom
            anchors.margins: 14

            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                ctx.clearRect(0, 0, width, height)

                var left = 34
                var right = 8
                var top = 8
                var bottom = 24
                var plotWidth = width - left - right
                var plotHeight = height - top - bottom

                ctx.strokeStyle = "#e5ecf5"
                ctx.lineWidth = 1
                for (var i = 0; i <= 4; ++i) {
                    var y = top + plotHeight * i / 4
                    ctx.beginPath()
                    ctx.moveTo(left, y)
                    ctx.lineTo(left + plotWidth, y)
                    ctx.stroke()
                }

                ctx.fillStyle = "#8a97a8"
                ctx.font = "11px sans-serif"
                ctx.fillText(Number(chartRoot.maximumValue).toFixed(1), 2, top + 8)
                ctx.fillText(Number(chartRoot.minimumValue).toFixed(1), 2, top + plotHeight)

                var values = chartRoot.samples || []
                if (values.length < 2)
                    return

                var minValue = chartRoot.minimumValue
                var maxValue = chartRoot.maximumValue
                if (maxValue <= minValue)
                    maxValue = minValue + 1

                ctx.strokeStyle = chartRoot.lineColor
                ctx.lineWidth = 2
                ctx.beginPath()

                for (var j = 0; j < values.length; ++j) {
                    var raw = Number(values[j])
                    var clamped = Math.max(minValue, Math.min(maxValue, raw))
                    var x = left + plotWidth * j / (values.length - 1)
                    var yValue = top + plotHeight - ((clamped - minValue) / (maxValue - minValue)) * plotHeight

                    if (j === 0)
                        ctx.moveTo(x, yValue)
                    else
                        ctx.lineTo(x, yValue)
                }

                ctx.stroke()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        /*
         * 顶部栏：连接开发板服务端。
         * hostField 默认是 127.0.0.1，调试 Windows 服务端时直接可用；
         * 连接开发板时改成开发板 IP。
         */
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 76
            color: "#182235"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 22
                spacing: 14

                ColumnLayout {
                    Layout.preferredWidth: 250
                    spacing: 2

                    Text {
                        text: "STM32MP157 监控客户端"
                        color: "#ffffff"
                        font.pixelSize: 18
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Text {
                        text: monitorClient.deviceId
                        color: "#aeb9c9"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 10
                    Layout.preferredHeight: 10
                    radius: 5
                    color: monitorClient.connected ? "#22c55e" : monitorClient.connecting ? "#f59e0b" : "#8a97a8"
                }

                Text {
                    text: monitorClient.connectionState
                    color: "#e8eef8"
                    font.pixelSize: 14
                    Layout.preferredWidth: 82
                }

                TextField {
                    id: hostField
                    Layout.preferredWidth: 190
                    text: monitorClient.host
                    placeholderText: "服务端 IP"
                    selectByMouse: true
                    onEditingFinished: monitorClient.host = text.trim()
                }

                TextField {
                    id: portField
                    Layout.preferredWidth: 92
                    text: String(monitorClient.port)
                    placeholderText: "端口"
                    selectByMouse: true
                    validator: IntValidator { bottom: 1; top: 65535 }
                    onEditingFinished: monitorClient.port = root.safeNumber(text, monitorClient.port)
                }

                Button {
                    text: "连接"
                    enabled: !monitorClient.connected && !monitorClient.connecting
                    onClicked: {
                        monitorClient.host = hostField.text.trim()
                        monitorClient.port = root.safeNumber(portField.text, monitorClient.port)
                        monitorClient.connectToServer()
                    }
                }

                Button {
                    text: "断开"
                    enabled: monitorClient.connected || monitorClient.connecting
                    onClicked: monitorClient.disconnectFromServer()
                }

                Button {
                    text: "心跳"
                    enabled: monitorClient.connected
                    onClicked: monitorClient.sendPing()
                }

                Button {
                    text: "刷新"
                    enabled: monitorClient.connected
                    onClicked: monitorClient.requestInfo()
                }

                Item {
                    Layout.fillWidth: true
                }

                Text {
                    text: monitorClient.lastUpdateText
                    color: "#aeb9c9"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    Layout.preferredWidth: 180
                }
            }
        }

        Flickable {
            id: bodyFlick

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: width
            contentHeight: bodyContent.height

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AlwaysOn
            }

            ScrollBar.horizontal: ScrollBar {
                policy: ScrollBar.AlwaysOff
            }

            Item {
                id: bodyContent

                width: bodyFlick.width
                height: Math.max(bodyFlick.height, bodyRow.implicitHeight + 36)

                RowLayout {
                    id: bodyRow

                    x: 18
                    y: 18
                    width: Math.max(0, parent.width - 36)
                    height: Math.max(bodyFlick.height - 36, implicitHeight)
                    spacing: 18

            /*
             * 左侧信息区：设备状态、设备信息、阈值设置、事件日志。
             */
            ColumnLayout {
                Layout.preferredWidth: 330
                Layout.fillHeight: true
                spacing: 10

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 98
                    radius: 8
                    color: "#ffffff"
                    border.color: "#dbe4ef"
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        Text {
                            text: "设备状态"
                            color: "#526070"
                            font.pixelSize: 14
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 14
                                Layout.preferredHeight: 14
                                radius: 7
                                color: root.statusColor(monitorClient.status)
                            }

                            Text {
                                text: root.statusText(monitorClient.status)
                                color: root.statusColor(monitorClient.status)
                                font.pixelSize: 24
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Text {
                            text: root.alarmText(monitorClient.alarm)
                            color: "#697386"
                            font.pixelSize: 14
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 122
                    radius: 8
                    color: "#ffffff"
                    border.color: "#dbe4ef"
                    border.width: 1

                    GridLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        columns: 2
                        rowSpacing: 6
                        columnSpacing: 14

                        Text { text: "设备名称"; color: "#697386"; font.pixelSize: 13 }
                        Text { text: monitorClient.deviceName; color: "#182235"; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: "设备编号"; color: "#697386"; font.pixelSize: 13 }
                        Text { text: monitorClient.deviceId; color: "#182235"; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: "平台"; color: "#697386"; font.pixelSize: 13 }
                        Text { text: monitorClient.devicePlatform; color: "#182235"; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: "采样周期"; color: "#697386"; font.pixelSize: 13 }
                        Text { text: monitorClient.dataIntervalMs > 0 ? monitorClient.dataIntervalMs + " ms" : "-"; color: "#182235"; font.pixelSize: 13 }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 208
                    radius: 8
                    color: "#ffffff"
                    border.color: "#dbe4ef"
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        Text {
                            text: "报警阈值"
                            color: "#283548"
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 12
                            rowSpacing: 5

                            Text { text: "温度上限"; color: "#697386"; font.pixelSize: 13 }
                            TextField {
                                id: temperatureMaxField
                                Layout.fillWidth: true
                                text: monitorClient.temperatureMax.toFixed(1)
                                selectByMouse: true
                                validator: DoubleValidator { bottom: -1000; top: 1000; decimals: 2 }
                            }

                            Text { text: "电压下限"; color: "#697386"; font.pixelSize: 13 }
                            TextField {
                                id: voltageMinField
                                Layout.fillWidth: true
                                text: monitorClient.voltageMin.toFixed(2)
                                selectByMouse: true
                                validator: DoubleValidator { bottom: 0; top: 1000; decimals: 3 }
                            }

                            Text { text: "电压上限"; color: "#697386"; font.pixelSize: 13 }
                            TextField {
                                id: voltageMaxField
                                Layout.fillWidth: true
                                text: monitorClient.voltageMax.toFixed(2)
                                selectByMouse: true
                                validator: DoubleValidator { bottom: 0; top: 1000; decimals: 3 }
                            }

                            Text { text: "振动上限"; color: "#697386"; font.pixelSize: 13 }
                            TextField {
                                id: vibrationMaxField
                                Layout.fillWidth: true
                                text: monitorClient.vibrationMax.toFixed(2)
                                selectByMouse: true
                                validator: DoubleValidator { bottom: 0; top: 1000; decimals: 3 }
                            }
                        }

                        Button {
                            Layout.fillWidth: true
                            text: "下发阈值"
                            enabled: monitorClient.connected
                            onClicked: monitorClient.updateThresholds(
                                           root.safeNumber(temperatureMaxField.text, monitorClient.temperatureMax),
                                           root.safeNumber(voltageMinField.text, monitorClient.voltageMin),
                                           root.safeNumber(voltageMaxField.text, monitorClient.voltageMax),
                                           root.safeNumber(vibrationMaxField.text, monitorClient.vibrationMax))
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 180
                    radius: 8
                    color: "#ffffff"
                    border.color: "#dbe4ef"
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: "事件日志"
                                color: "#283548"
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                Layout.fillWidth: true
                            }

                            Button {
                                text: "清空"
                                Layout.preferredWidth: 72
                                onClicked: monitorClient.clearLog()
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: monitorClient.eventLog
                            spacing: 6

                            delegate: Rectangle {
                                id: logDelegate

                                required property int index
                                required property var modelData

                                width: ListView.view.width
                                height: logText.implicitHeight + 16
                                radius: 6
                                color: index % 2 === 0 ? "#f6f8fb" : "#ffffff"

                                Text {
                                    id: logText
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    text: logDelegate.modelData.time + "  " + logDelegate.modelData.text
                                    color: "#3f4b5b"
                                    font.pixelSize: 12
                                    wrapMode: Text.Wrap
                                }
                            }
                        }
                    }
                }
            }

            /*
             * 右侧主监控区：实时数值和趋势曲线。
             */
            ColumnLayout {
                id: mainPanel

                /*
                 * 右侧主面板采用响应式列数：
                 * - 宽度足够时，实时数据 4 列、曲线 2 列。
                 * - 宽度变窄时，自动降为 2 列或 1 列。
                 * 这样窗口被缩小时不会把卡片压成很窄，避免文字和数字重叠。
                 */
                readonly property int metricColumnCount: width >= 760 ? 4 : width >= 360 ? 2 : 1
                readonly property int chartColumnCount: width >= 620 ? 2 : 1

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 260
                spacing: 14

                GridLayout {
                    Layout.fillWidth: true
                    columns: mainPanel.metricColumnCount
                    columnSpacing: 14
                    rowSpacing: 14

                    MetricTile {
                        title: "温度"
                        value: root.numberText(monitorClient.temperature, 1)
                        unit: "C"
                        subtitle: "上限 " + monitorClient.temperatureMax.toFixed(1) + " C"
                        accent: "#dc2626"
                    }

                    MetricTile {
                        title: "电压"
                        value: root.numberText(monitorClient.voltage, 2)
                        unit: "V"
                        subtitle: monitorClient.voltageMin.toFixed(2) + " - " + monitorClient.voltageMax.toFixed(2) + " V"
                        accent: "#2563eb"
                    }

                    MetricTile {
                        title: "电流"
                        value: root.numberText(monitorClient.current, 2)
                        unit: "A"
                        subtitle: "实时采样"
                        accent: "#0891b2"
                    }

                    MetricTile {
                        title: "振动"
                        value: root.numberText(monitorClient.vibration, 2)
                        unit: ""
                        subtitle: "上限 " + monitorClient.vibrationMax.toFixed(2)
                        accent: "#7c3aed"
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    columns: mainPanel.chartColumnCount
                    columnSpacing: 14
                    rowSpacing: 14

                    TrendChart {
                        title: "温度趋势"
                        samples: monitorClient.temperatureHistory
                        lineColor: "#dc2626"
                        minimumValue: 0
                        maximumValue: Math.max(100, monitorClient.temperatureMax + 10)
                        unit: "C"
                    }

                    TrendChart {
                        title: "电压趋势"
                        samples: monitorClient.voltageHistory
                        lineColor: "#2563eb"
                        minimumValue: Math.max(0, monitorClient.voltageMin - 0.5)
                        maximumValue: monitorClient.voltageMax + 0.5
                        unit: "V"
                    }

                    TrendChart {
                        title: "电流趋势"
                        samples: monitorClient.currentHistory
                        lineColor: "#0891b2"
                        minimumValue: 0
                        maximumValue: 2
                        unit: "A"
                    }

                    TrendChart {
                        title: "振动趋势"
                        samples: monitorClient.vibrationHistory
                        lineColor: "#7c3aed"
                        minimumValue: 0
                        maximumValue: Math.max(2, monitorClient.vibrationMax + 0.5)
                        unit: ""
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    radius: 8
                    color: monitorClient.lastError.length > 0 ? "#fff5f5" : "#eef6ff"
                    border.color: monitorClient.lastError.length > 0 ? "#fed7d7" : "#cfe3ff"

                    Text {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        verticalAlignment: Text.AlignVCenter
                        text: monitorClient.lastError.length > 0 ? monitorClient.lastError : "通信状态正常"
                        color: monitorClient.lastError.length > 0 ? "#c53030" : "#2563eb"
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                }
            }
                }
            }
        }
    }

    /*
     * 服务端确认阈值后，后端会发出 thresholdsChanged。
     * 这里把输入框同步为服务端最终值，避免界面显示和服务端实际阈值不一致。
     */
    Connections {
        target: monitorClient

        function onThresholdsChanged() {
            temperatureMaxField.text = monitorClient.temperatureMax.toFixed(1)
            voltageMinField.text = monitorClient.voltageMin.toFixed(2)
            voltageMaxField.text = monitorClient.voltageMax.toFixed(2)
            vibrationMaxField.text = monitorClient.vibrationMax.toFixed(2)
        }
    }
}
