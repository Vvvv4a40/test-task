import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: window
    width: 1040
    height: 680
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: "Touchstone Viewer"
    color: "#f6f7f2"

    header: Rectangle {
        height: 64
        color: "#ffffff"
        border.color: "#d8ded2"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            spacing: 14

            Button {
                id: openButton
                Layout.preferredWidth: 118
                Layout.preferredHeight: 38
                text: "Открыть"
                onClicked: controller.openFileDialog()

                background: Rectangle {
                    radius: 6
                    color: openButton.down ? "#0f4f44" : (openButton.hovered ? "#176b5d" : "#0f766e")
                }
                contentItem: Text {
                    text: openButton.text
                    color: "#ffffff"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: controller.fileName.length > 0 ? controller.fileName : "Файл не загружен"
                    elide: Text.ElideMiddle
                    color: "#1d2520"
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }

                Label {
                    Layout.fillWidth: true
                    text: controller.statusMessage
                    elide: Text.ElideRight
                    color: "#69746a"
                    font.pixelSize: 12
                }
            }

            Label {
                text: controller.pointCount > 0 ? controller.pointCount + " точек" : ""
                color: "#445047"
                font.pixelSize: 13
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: errorText.implicitHeight + 22
            visible: controller.errorMessage.length > 0
            radius: 6
            color: "#fff4ef"
            border.color: "#e1a18d"

            Label {
                id: errorText
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                verticalAlignment: Text.AlignVCenter
                text: controller.errorMessage
                color: "#8f2d16"
                font.pixelSize: 13
                wrapMode: Text.Wrap
            }
        }

        Rectangle {
            id: chartFrame
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#ffffff"
            border.color: "#cfd8ce"

            Canvas {
                id: chart
                anchors.fill: parent
                anchors.margins: 12
                renderTarget: Canvas.Image

                onPaint: {
                    var ctx = getContext("2d")
                    var w = width
                    var h = height
                    ctx.clearRect(0, 0, w, h)

                    ctx.fillStyle = "#ffffff"
                    ctx.fillRect(0, 0, w, h)

                    var left = 68
                    var right = 24
                    var top = 24
                    var bottom = 54
                    var plotW = Math.max(1, w - left - right)
                    var plotH = Math.max(1, h - top - bottom)
                    var points = controller.points

                    ctx.font = "12px sans-serif"
                    ctx.textBaseline = "middle"
                    ctx.lineWidth = 1

                    if (!points || points.length === 0) {
                        ctx.fillStyle = "#69746a"
                        ctx.textAlign = "center"
                        ctx.fillText("Файл не загружен", w / 2, h / 2)
                        drawAxis(ctx, left, top, plotW, plotH)
                        return
                    }

                    var xMin = controller.minFrequency
                    var xMax = controller.maxFrequency
                    var yMin = controller.minLogMag
                    var yMax = controller.maxLogMag

                    if (Math.abs(xMax - xMin) < 1e-12) {
                        xMin -= 1
                        xMax += 1
                    }
                    if (Math.abs(yMax - yMin) < 1e-12) {
                        yMin -= 1
                        yMax += 1
                    }

                    var yPad = (yMax - yMin) * 0.08
                    yMin -= yPad
                    yMax += yPad

                    drawGrid(ctx, left, top, plotW, plotH, xMin, xMax, yMin, yMax)

                    ctx.beginPath()
                    for (var i = 0; i < points.length; ++i) {
                        var x = mapX(points[i].frequency, xMin, xMax, left, plotW)
                        var y = mapY(points[i].logMag, yMin, yMax, top, plotH)
                        if (i === 0) {
                            ctx.moveTo(x, y)
                        } else {
                            ctx.lineTo(x, y)
                        }
                    }
                    ctx.strokeStyle = "#0f766e"
                    ctx.lineWidth = 2
                    ctx.stroke()

                    if (points.length <= 800) {
                        ctx.fillStyle = "#113f36"
                        for (var j = 0; j < points.length; ++j) {
                            var px = mapX(points[j].frequency, xMin, xMax, left, plotW)
                            var py = mapY(points[j].logMag, yMin, yMax, top, plotH)
                            ctx.beginPath()
                            ctx.arc(px, py, 2.4, 0, Math.PI * 2)
                            ctx.fill()
                        }
                    }

                    drawAxis(ctx, left, top, plotW, plotH)

                    ctx.save()
                    ctx.translate(14, top + plotH / 2)
                    ctx.rotate(-Math.PI / 2)
                    ctx.fillStyle = "#445047"
                    ctx.textAlign = "center"
                    ctx.fillText("S11 LogMag, dB", 0, 0)
                    ctx.restore()

                    ctx.fillStyle = "#445047"
                    ctx.textAlign = "center"
                    ctx.fillText("Frequency, Hz", left + plotW / 2, h - 16)
                }

                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                Connections {
                    target: controller
                    function onPointsChanged() { chart.requestPaint() }
                    function onBoundsChanged() { chart.requestPaint() }
                    function onErrorMessageChanged() { chart.requestPaint() }
                }
            }
        }
    }

    function mapX(value, minValue, maxValue, left, plotW) {
        return left + (value - minValue) / (maxValue - minValue) * plotW
    }

    function mapY(value, minValue, maxValue, top, plotH) {
        return top + (maxValue - value) / (maxValue - minValue) * plotH
    }

    function drawAxis(ctx, left, top, plotW, plotH) {
        ctx.strokeStyle = "#3e4a42"
        ctx.lineWidth = 1
        ctx.beginPath()
        ctx.moveTo(left, top)
        ctx.lineTo(left, top + plotH)
        ctx.lineTo(left + plotW, top + plotH)
        ctx.stroke()
    }

    function drawGrid(ctx, left, top, plotW, plotH, xMin, xMax, yMin, yMax) {
        ctx.strokeStyle = "#e7ebe4"
        ctx.fillStyle = "#566157"
        ctx.lineWidth = 1
        ctx.font = "11px sans-serif"

        var yTicks = 5
        for (var i = 0; i <= yTicks; ++i) {
            var ratioY = i / yTicks
            var y = top + ratioY * plotH
            var yValue = yMax - ratioY * (yMax - yMin)
            ctx.beginPath()
            ctx.moveTo(left, y)
            ctx.lineTo(left + plotW, y)
            ctx.stroke()
            ctx.textAlign = "right"
            ctx.textBaseline = "middle"
            ctx.fillText(yValue.toFixed(1), left - 8, y)
        }

        var xTicks = 4
        for (var j = 0; j <= xTicks; ++j) {
            var ratioX = j / xTicks
            var x = left + ratioX * plotW
            var xValue = xMin + ratioX * (xMax - xMin)
            ctx.beginPath()
            ctx.moveTo(x, top)
            ctx.lineTo(x, top + plotH)
            ctx.stroke()
            ctx.textAlign = "center"
            ctx.textBaseline = "top"
            ctx.fillText(formatFrequency(xValue), x, top + plotH + 8)
        }
    }

    function formatFrequency(value) {
        var absValue = Math.abs(value)
        if (absValue >= 1e9) {
            return trimNumber(value / 1e9) + "G"
        }
        if (absValue >= 1e6) {
            return trimNumber(value / 1e6) + "M"
        }
        if (absValue >= 1e3) {
            return trimNumber(value / 1e3) + "k"
        }
        return trimNumber(value)
    }

    function trimNumber(value) {
        var fixed = value.toFixed(Math.abs(value) >= 100 ? 0 : 2)
        return fixed.replace(/\.?0+$/, "")
    }
}
