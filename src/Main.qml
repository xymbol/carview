import QtQuick
import QtQuick.Controls
import QtQuick3D
import Carview

ApplicationWindow {
    id: win
    // A 1060x480 car screen; any car screen works, the view follows the window.
    width: 1060
    height: 480
    minimumWidth: 480
    minimumHeight: 320
    visible: true
    title: "Carview"
    color: pal.skyBottom
    visibility: startFullScreen ? Window.FullScreen : Window.AutomaticVisibility


    readonly property Drive car: drive
    property bool helpVisible: false
    readonly property bool night: car.night
    // The sky follows the car's night mode. The text over it takes the Omarchy theme's colours
    // (the same roles as gauges and cartop) when the theme agrees with the car, a dark theme at
    // night and a light one by day, as night sync keeps it; otherwise its own, made to read on
    // this sky.
    readonly property bool themeFits: theme.light === !night
    readonly property var pal: night ? {
        "skyTop": "#020409", "skyBottom": "#0e1628",
        "text": themeFits ? theme.text : "#eef3fb", "dim": themeFits ? theme.label : "#8e98a8",
        "north": themeFits ? theme.danger : "#ff5a52"
    } : {
        "skyTop": "#8fbde6", "skyBottom": "#e3edf6",
        "text": themeFits ? theme.text : "#10151c", "dim": themeFits ? theme.label : "#55606c",
        "north": themeFits ? theme.danger : "#d0342c"
    }
    // The camera sits behind and above the car and pulls back as it speeds up.
    readonly property real back: 9 + 26 * car.zoom
    readonly property real lift: 3.6 + 9 * car.zoom
    readonly property real pitch: Math.atan2(lift - 0.8, back + 6) * 180 / Math.PI
    readonly property real fov: 50

    // The same keys as gauges for the same jobs.
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    // Esc only closes the keys overlay; it never quits.
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "U"; context: Qt.ApplicationShortcut; onActivated: units.toggle() }
    Shortcut { sequence: "T"; context: Qt.ApplicationShortcut; onActivated: win.car.clearTrail() }
    Shortcut {
        sequence: "F"
        context: Qt.ApplicationShortcut
        onActivated: win.visibility = win.visibility === Window.FullScreen ? Window.AutomaticVisibility : Window.FullScreen
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: win.pal.skyTop }
            GradientStop { position: 0.45; color: win.pal.skyBottom }
        }
    }

    View3D {
        id: view
        anchors.fill: parent
        camera: camera
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Transparent
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
            fog: Fog {
                enabled: true
                color: win.pal.skyBottom
                depthEnabled: true
                depthNear: 160
                depthFar: 650
            }
        }

        DirectionalLight {
            eulerRotation: Qt.vector3d(-55, -35, 0)
            brightness: win.night ? 0.12 : 1.15
            ambientColor: win.night ? "#1a2336" : "#8a939c"
            castsShadow: true
            shadowFactor: 55
            shadowMapQuality: Light.ShadowMapQualityHigh
            shadowMapFar: 120
        }

        // The ground: a grid with a line every 10 m. It moves with the car in 10 m steps, so
        // the lines stay put and stream past.
        Model {
            source: "#Rectangle"
            eulerRotation.x: -90
            position: Qt.vector3d(Math.round(win.car.x / 10) * 10, 0, -Math.round(win.car.y / 10) * 10)
            scale: Qt.vector3d(20, 20, 1)
            receivesShadows: true
            materials: PrincipledMaterial {
                id: groundMaterial
                readonly property Texture grid: Texture {
                    source: win.night ? "qrc:/grid-night.png" : "qrc:/grid-day.png"
                    scaleU: 200
                    scaleV: 200
                    tilingModeHorizontal: Texture.Repeat
                    tilingModeVertical: Texture.Repeat
                    generateMipmaps: true
                    mipFilter: Texture.Linear
                }
                baseColorMap: grid
                emissiveMap: win.night ? grid : null
                emissiveFactor: win.night ? Qt.vector3d(1, 1, 1) : Qt.vector3d(0, 0, 0)
                roughness: 0.95
            }
        }

        Model {
            geometry: TrailGeometry { drive: win.car; width: 3.4 }
            receivesShadows: true
            materials: PrincipledMaterial {
                baseColor: theme.accent
                emissiveFactor: win.night ? Qt.vector3d(0.7, 0.7, 0.7) : Qt.vector3d(0.15, 0.15, 0.15)
                emissiveMap: null
                cullMode: Material.NoCulling
                roughness: 0.6
            }
        }

        Node {
            position: Qt.vector3d(win.car.x, 0, -win.car.y)
            eulerRotation.y: -win.car.heading
            visible: win.car.hasPose

            CarModel { night: win.night; braking: win.car.braking }

            // One beam per lamp, aimed down onto the road so each lights an oval pool rather
            // than a long wedge, with a soft edge.
            Repeater3D {
                model: [-0.58, 0.58]
                delegate: SpotLight {
                    position: Qt.vector3d(modelData, 0.8, -2.1)
                    eulerRotation: Qt.vector3d(-17, modelData < 0 ? 4 : -4, 0)
                    color: "#fff4e0"
                    brightness: win.night ? 18 : 0
                    coneAngle: 34
                    innerConeAngle: 6
                    quadraticFade: 0.035
                    castsShadow: false
                }
            }
            // A red glow on the road behind while braking.
            PointLight {
                position: Qt.vector3d(0, 0.7, 2.6)
                color: "#ff2a1a"
                brightness: win.car.braking ? (win.night ? 1.6 : 0.8) : 0
                quadraticFade: 0.6
                castsShadow: false
            }

            PerspectiveCamera {
                id: camera
                position: Qt.vector3d(0, win.lift, win.back)
                eulerRotation.x: -win.pitch
                fieldOfView: win.fov
                clipNear: 0.5
                clipFar: 2000
            }
        }
    }

    // Compass points along the horizon, where a point far away at that bearing would be.
    Item {
        id: compass
        anchors.fill: parent
        readonly property real focal: (height / 2) / Math.tan(win.fov / 2 * Math.PI / 180)
        readonly property real horizon: height / 2 - focal * Math.tan(win.pitch * Math.PI / 180)
        visible: win.car.hasPose
        Repeater {
            model: [["N", 0], ["NE", 45], ["E", 90], ["SE", 135], ["S", 180], ["SW", 225], ["W", 270], ["NW", 315]]
            delegate: Text {
                readonly property real rel: ((modelData[1] - win.car.heading) % 360 + 540) % 360 - 180
                readonly property real centre: compass.width / 2 + compass.focal * Math.tan(rel * Math.PI / 180)
                // Only the middle of the horizon, clear of the speed and the heading on top.
                visible: Math.abs(rel) < 70 && Math.abs(centre - compass.width / 2) < compass.width * 0.28
                x: centre - width / 2
                y: compass.horizon - height - 4
                text: modelData[0]
                color: modelData[0] === "N" ? win.pal.north : win.pal.dim
                font.pixelSize: Math.round(win.height * 0.045)
                font.weight: Font.DemiBold
            }
        }
    }

    // Speed and gear on the left, heading and GPS on the right. Tapping the speed switches
    // between km/h and mph, as U does.
    Row {
        id: speedRow
        x: win.height * 0.05
        y: win.height * 0.04
        spacing: win.height * 0.02
        Text {
            text: win.car.speed < 0 ? "--" : Math.round(units.speed(win.car.speed))
            color: win.pal.text
            font.pixelSize: Math.round(win.height * 0.2)
            font.weight: Font.Bold
        }
        Column {
            topPadding: win.height * 0.04
            Text { text: units.speedLabel; color: win.pal.dim; font.pixelSize: Math.round(win.height * 0.05) }
            Text {
                text: win.car.gear
                color: win.pal.text
                font.pixelSize: Math.round(win.height * 0.07)
                font.weight: Font.Bold
            }
        }
    }
    MouseArea {
        x: speedRow.x
        y: speedRow.y
        width: speedRow.width
        height: speedRow.height
        onClicked: units.toggle()
    }
    Column {
        anchors.right: parent.right
        anchors.rightMargin: win.height * 0.05
        y: win.height * 0.05
        Text {
            anchors.right: parent.right
            visible: win.car.hasPose
            readonly property int degrees: Math.round(win.car.heading) % 360
            text: ["N", "NE", "E", "SE", "S", "SW", "W", "NW"][Math.round(degrees / 45) % 8] + " " + degrees + "°"
            color: win.pal.text
            font.pixelSize: Math.round(win.height * 0.06)
            font.weight: Font.DemiBold
        }
        Text {
            anchors.right: parent.right
            text: !win.car.session ? qsTr("Waiting for a car session")
                : !win.car.fix ? qsTr("No GPS")
                : qsTr("%n satellites", "", win.car.satellites)
            color: win.pal.dim
            font.pixelSize: Math.round(win.height * 0.04)
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: win.helpVisible
        color: theme.background
        opacity: 0.97
        TapHandler { onTapped: win.helpVisible = false }
        Column {
            anchors.centerIn: parent
            spacing: 8
            Repeater {
                model: [
                    ["U", qsTr("Switch between km/h and mph (or tap the speed)")],
                    ["T", qsTr("Start the trail over")],
                    ["F", qsTr("Full screen")],
                    ["?, Esc", qsTr("Show or hide this help")],
                    ["Q", qsTr("Quit")]
                ]
                delegate: Row {
                    required property var modelData
                    spacing: 24
                    Text { width: 90; text: modelData[0]; color: theme.accent; font.pixelSize: 16; font.weight: Font.DemiBold }
                    Text { text: modelData[1]; color: theme.text; font.pixelSize: 16 }
                }
            }
        }
    }
}
