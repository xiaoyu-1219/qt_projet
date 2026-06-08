import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 380
    height: 560
    minimumWidth: 340
    minimumHeight: 500
    visible: true
    title: qsTr("Suiji Calculator")
    color: "#eef2f6"

    property string expression: "0"
    property bool justCalculated: false

    function appendValue(value) {
        if (justCalculated && isDigit(value)) {
            expression = value
        } else if (justCalculated && value === ".") {
            expression = "0."
        } else if (justCalculated) {
            expression += value
        } else if (expression === "0" && isDigit(value)) {
            expression = value
        } else if (value === ".") {
            expression += canAppendDot() ? "." : ""
        } else {
            expression += value
        }
        justCalculated = false
    }

    function isDigit(value) {
        return value >= "0" && value <= "9"
    }

    function canAppendDot() {
        var parts = expression.split(/[+\-*/]/)
        return parts[parts.length - 1].indexOf(".") === -1
    }

    function clearAll() {
        expression = "0"
        justCalculated = false
    }

    function backspace() {
        expression = expression.length > 1 ? expression.slice(0, -1) : "0"
        justCalculated = false
    }

    function calculate() {
        var source = expression
        if (!/^[0-9+\-*/. ]+$/.test(source)) {
            expression = "错误"
            justCalculated = true
            return
        }

        try {
            var result = Function("return (" + source + ")")()
            if (!isFinite(result)) {
                expression = "错误"
            } else {
                expression = Number(result.toFixed(10)).toString()
            }
        } catch (error) {
            expression = "错误"
        }
        justCalculated = true
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Image {
                source: "assets/app_icon.png"
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
                fillMode: Image.PreserveAspectFit
            }

            Text {
                text: qsTr("Suiji Calculator")
                font.pixelSize: 20
                font.bold: true
                color: "#1f2937"
                Layout.fillWidth: true
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 106
            radius: 8
            color: "#ffffff"
            border.color: "#d6dde8"

            Text {
                anchors.fill: parent
                anchors.margins: 18
                text: root.expression
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideLeft
                font.pixelSize: 36
                color: "#111827"
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 4
            rowSpacing: 10
            columnSpacing: 10

            Repeater {
                model: [
                    "C", "⌫", "/", "*",
                    "7", "8", "9", "-",
                    "4", "5", "6", "+",
                    "1", "2", "3", "=",
                    "0", "."
                ]

                Button {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.columnSpan: modelData === "0" ? 2 : 1
                    text: modelData
                    font.pixelSize: 22
                    hoverEnabled: true

                    background: Rectangle {
                        radius: 8
                        color: parent.down ? "#bdcbe0"
                            : parent.text === "=" ? "#2563eb"
                            : parent.text === "C" ? "#dc2626"
                            : parent.text === "+" || parent.text === "-" || parent.text === "*" || parent.text === "/" ? "#e4ebf5"
                            : parent.hovered ? "#f8fafc"
                            : "#ffffff"
                        border.color: "#cbd5e1"
                    }

                    contentItem: Text {
                        text: parent.text
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font: parent.font
                        color: parent.text === "=" || parent.text === "C" ? "#ffffff" : "#111827"
                    }

                    onClicked: {
                        if (text === "C") {
                            root.clearAll()
                        } else if (text === "⌫") {
                            root.backspace()
                        } else if (text === "=") {
                            root.calculate()
                        } else {
                            root.appendValue(text)
                        }
                    }
                }
            }
        }
    }
}
