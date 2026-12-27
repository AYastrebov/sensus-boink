// SPDX-License-Identifier: MIT
// Booboink. Qt 5.1: QtQuick 2.0 and ES5 only; no QtQuick.Controls.
import QtQuick 2.0

Item {
    id: root
    width: 768
    height: 1024

    // Set by the kit's host.
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int banner: 0
    property int full: 0

    // Set by host/boink.c. nativeReady stays zero in the PC-only page test.
    property int fps: 0
    property int triangles: 0
    property int nativeReady: 0
    property string status: "waiting for GLES 2"
    property int look: 0
    property int boinks: 0                  // since the start
    property var lookNames: ["Studio", "Soap bubble", "Liquid metal", "Stress map"]

    // The native viewport and this area use the same margins as host/boink.c.
    property int areaTop: root.full ? 92 : 76
    property int areaBottom: root.full ? 104 : 88
    property int areaX: root.placeX
    property int areaY: root.placeY + root.areaTop
    property int areaWidth: root.placeWidth
    property int areaHeight: Math.max(0, root.placeHeight - root.areaTop - root.areaBottom)

    property int quality: 0
    property var qualityNames: ["full quality", "plain edges", "matte", "smaller picture"]

    signal wantsFullScreen()
    signal nextLook()
    // Absolute screen coordinates; action 1 press, 2 drag, 0 release.
    signal touched(int action, int x, int y)

    Rectangle {
        x: root.placeX
        y: root.placeY - root.banner
        width: root.placeWidth
        height: root.banner
        visible: root.banner > 0
        color: "#301e2a"
        Image { id: logo; x: 26; anchors.verticalCenter: parent.verticalCenter; source: "logo.png" }
        Text {
            anchors.left: logo.right
            anchors.leftMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            text: "Booboink"
            color: "#ffffff"
            font.pixelSize: 44
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: "beta"
            color: "#d9a9b4"
            font.pixelSize: 22
        }
    }

    Rectangle {
        x: root.placeX
        y: root.placeY
        width: root.placeWidth
        height: root.placeHeight
        color: "#52333f"
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#754a56" }
            GradientStop { position: 0.55; color: "#52333f" }
            GradientStop { position: 1.0; color: "#301e2a" }
        }
        clip: true
    }

    Text {
        x: root.placeX + 24
        y: root.placeY + 12
        width: Math.max(0, root.placeWidth - 280)
        text: root.nativeReady ? root.lookNames[root.look] : "Booboink"
        color: "#ffffff"
        font.pixelSize: 30
        elide: Text.ElideRight
    }
    Text {
        x: root.placeX + 24
        y: root.placeY + 50
        width: Math.max(0, root.placeWidth - 280)
        objectName: "status"
        text: root.boinks > 0 ? "Boinks: " + root.boinks : root.status
        color: "#c9a3ac"
        font.pixelSize: 19
        elide: Text.ElideRight
    }
    Button {
        objectName: "nextLook"
        x: root.placeX + root.placeWidth - 240
        y: root.placeY + 10
        width: 220
        height: 60
        visible: root.nativeReady !== 0
        label: "Next look"
        pixels: 24
        base: "#7a2338"
        onTapped: root.nextLook()
    }

    Item {
        id: areaArea
        x: root.areaX
        y: root.areaY
        width: root.areaWidth
        height: root.areaHeight
        visible: width > 0 && height > 0

        Rectangle { anchors.fill: parent; color: "#3a2530" }

        Item {
            id: fallback
            objectName: "fallback"
            anchors.fill: parent
            visible: root.nativeReady === 0
            Row {
                anchors.centerIn: parent
                spacing: 12
                Repeater {
                    model: ["#b3203c", "#e23e59"]
                    Rectangle {
                        width: Math.max(1, Math.min(fallback.width * 0.5, fallback.height) * 0.60)
                        height: width
                        radius: width * 0.3
                        color: modelData
                        opacity: 0.88
                    }
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                text: "No picture: OpenGL ES 2 did not start"
                color: "#d9a9b4"
                font.pixelSize: 18
            }
        }

        MouseArea {
            id: touchArea
            objectName: "boinkTouch"
            anchors.fill: parent
            onPressed: root.touched(1, root.areaX + mouse.x, root.areaY + mouse.y)
            onPositionChanged: if (pressed) root.touched(2, root.areaX + mouse.x, root.areaY + mouse.y)
            onReleased: root.touched(0, root.areaX + mouse.x, root.areaY + mouse.y)
            // the unit took the finger away (another view came): let go, or the panel stays held
            onCanceled: root.touched(0, root.areaX, root.areaY)
        }
    }

    Text {
        x: root.placeX + 24
        y: root.placeY + root.placeHeight - 68
        width: Math.max(0, root.placeWidth - (root.full ? 48 : 280))
        text: "Not for use while driving"
        color: "#c9a3ac"
        font.pixelSize: 20
        elide: Text.ElideRight
    }
    Text {
        x: root.placeX + 24
        y: root.placeY + root.placeHeight - 38
        width: Math.max(0, root.placeWidth - (root.full ? 48 : 280))
        text: root.fps + " fps  |  " + root.qualityNames[root.quality]
        color: "#a07f89"
        font.pixelSize: 17
        elide: Text.ElideRight
    }
    Button {
        objectName: "fullScreen"
        x: root.placeX + root.placeWidth - 240
        y: root.placeY + root.placeHeight - 78
        width: 220
        height: 64
        visible: !root.full
        label: "Full screen"
        pixels: 24
        base: "#7a2338"
        onTapped: root.wantsFullScreen()
    }
}
