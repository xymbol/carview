import QtQuick
import QtQuick3D

// A small dark grey hatchback built from boxes and cylinders, about a 4.1 m city car, with no
// make's details. Units are metres; the front points to -z.
Node {
    id: car
    property bool night: false
    property bool braking: false

    readonly property PrincipledMaterial paint: PrincipledMaterial {
        baseColor: "#5d6166"
        metalness: 0.25
        roughness: 0.32
        clearcoatAmount: 0.6
    }
    readonly property PrincipledMaterial glass: PrincipledMaterial {
        baseColor: "#0d1117"
        metalness: 0.1
        roughness: 0.08
    }
    readonly property PrincipledMaterial trim: PrincipledMaterial {
        baseColor: "#121315"
        roughness: 0.6
    }
    readonly property PrincipledMaterial tyre: PrincipledMaterial {
        baseColor: "#0b0b0c"
        roughness: 0.95
    }
    readonly property PrincipledMaterial rim: PrincipledMaterial {
        baseColor: "#8d9196"
        metalness: 0.8
        roughness: 0.3
    }
    readonly property PrincipledMaterial headlight: PrincipledMaterial {
        baseColor: "#dfe7ef"
        emissiveFactor: car.night ? Qt.vector3d(4, 4, 3.6) : Qt.vector3d(0.6, 0.6, 0.6)
    }
    readonly property PrincipledMaterial taillight: PrincipledMaterial {
        baseColor: "#5a0b0b"
        emissiveFactor: car.braking ? Qt.vector3d(9, 0.5, 0.35)
            : car.night ? Qt.vector3d(3, 0.15, 0.1) : Qt.vector3d(0.8, 0.05, 0.03)
    }
    readonly property PrincipledMaterial brakeLight: PrincipledMaterial {
        baseColor: car.braking ? "#ff2a1a" : "#3a0808"
        emissiveFactor: car.braking ? Qt.vector3d(9, 0.5, 0.35) : Qt.vector3d(0, 0, 0)
    }

    // #Cube is 100 units on a side and #Cylinder 100 tall with a radius of 50, so sizes in
    // metres are scaled by 1/100.
    component Box: Model {
        property vector3d size: Qt.vector3d(1, 1, 1)
        source: "#Cube"
        scale: size.times(0.01)
        castsShadows: true
    }

    // Lower body, bonnet and the cabin.
    Box { size: Qt.vector3d(1.76, 0.56, 4.05); y: 0.6; materials: car.paint }
    Box { size: Qt.vector3d(1.7, 0.14, 1.15); y: 0.9; z: -1.42; eulerRotation.x: -7; materials: car.paint }
    Box { size: Qt.vector3d(1.62, 0.5, 2.05); y: 1.12; z: 0.42; materials: car.glass }
    Box { size: Qt.vector3d(1.6, 0.07, 1.72); y: 1.4; z: 0.48; materials: car.paint }
    // Windscreen and hatch, leaning back and forward.
    Box { size: Qt.vector3d(1.52, 0.04, 0.95); y: 1.12; z: -0.86; eulerRotation.x: 36; materials: car.glass }
    Box { size: Qt.vector3d(1.5, 0.04, 0.6); y: 1.12; z: 1.62; eulerRotation.x: -58; materials: car.glass }
    // Sills, bumpers, mirrors.
    Box { size: Qt.vector3d(1.8, 0.16, 3.4); y: 0.36; materials: car.trim }
    Box { size: Qt.vector3d(1.74, 0.2, 0.12); y: 0.42; z: -2.05; materials: car.trim }
    Box { size: Qt.vector3d(1.74, 0.2, 0.12); y: 0.42; z: 2.05; materials: car.trim }
    Box { size: Qt.vector3d(0.18, 0.12, 0.22); x: -0.95; y: 1.02; z: -0.5; materials: car.trim }
    Box { size: Qt.vector3d(0.18, 0.12, 0.22); x: 0.95; y: 1.02; z: -0.5; materials: car.trim }
    // Lights, glowing at night.
    Box { size: Qt.vector3d(0.42, 0.09, 0.05); x: -0.58; y: 0.8; z: -2.03; materials: car.headlight; castsShadows: false }
    Box { size: Qt.vector3d(0.42, 0.09, 0.05); x: 0.58; y: 0.8; z: -2.03; materials: car.headlight; castsShadows: false }
    Box { size: Qt.vector3d(0.4, 0.12, 0.05); x: -0.6; y: 0.88; z: 2.03; materials: car.taillight; castsShadows: false }
    Box { size: Qt.vector3d(0.4, 0.12, 0.05); x: 0.6; y: 0.88; z: 2.03; materials: car.taillight; castsShadows: false }

    // The high brake light above the hatch.
    Box { size: Qt.vector3d(0.5, 0.05, 0.04); y: 1.43; z: 1.34; materials: car.brakeLight; castsShadows: false }

    Repeater3D {
        model: [Qt.vector3d(-0.8, 0.32, -1.3), Qt.vector3d(0.8, 0.32, -1.3),
                Qt.vector3d(-0.8, 0.32, 1.28), Qt.vector3d(0.8, 0.32, 1.28)]
        delegate: Node {
            position: modelData
            eulerRotation.z: 90
            Model { source: "#Cylinder"; scale: Qt.vector3d(0.0064, 0.0022, 0.0064); materials: car.tyre; castsShadows: true }
            Model { source: "#Cylinder"; scale: Qt.vector3d(0.0042, 0.0023, 0.0042); materials: car.rim }
        }
    }
}
