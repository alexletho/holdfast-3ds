// The mice, drawn from scratch for the 3DS and split into parts for the puppet system (see Rig.swift).
// Design space: 100 units per board cell.
import CoreGraphics
import Foundation
import HoldfastCore
import HoldfastArt

// MARK: - Mouse (seen from above, walking up the lane toward the wall)

private let mouseFur = RGB(0xA89EC2), mousePink = RGB(0xF4A3BA)

func mouseRig() -> RigSpec {
    var parts: [PartSpec] = []
    parts.append(PartSpec(name: "tail", role: "TAIL", parent: "body", pivot: (50, 76)) { p in
        p.limb([(50, 74), (61, 87), (51, 99)], mousePink, width: 3.6)
    })
    for (name, role, x, y) in [("leg_bl", "LEG_BL", 35.5, 70.0), ("leg_br", "LEG_BR", 64.5, 70.0), ("leg_fl", "LEG_FL", 35.0, 47.0), ("leg_fr", "LEG_FR", 65.0, 47.0)]
        as [(String, String, CGFloat, CGFloat)] {
        parts.append(PartSpec(name: name, role: role, parent: "body", pivot: (x, y)) { p in
            p.shade(Pen.ellipse(x, y, 4.6, 3.8), mousePink, gloss: false, lineWidth: 2.6)
        })
    }
    parts.append(PartSpec(name: "body", role: "BODY", parent: nil, pivot: (50, 60)) { p in
        p.shade(Pen.ellipse(50, 60, 17, 19.5), mouseFur)
        p.fill(Pen.ellipse(50, 63, 6, 11), mouseFur.lighter(0.28))   // a paler back stripe
    })
    for (side, x, px) in [("l", 36.5, 41.0), ("r", 63.5, 59.0)] as [(String, CGFloat, CGFloat)] {
        parts.append(PartSpec(name: "ear_\(side)", role: side == "l" ? "EAR_L" : "EAR_R", parent: "head", pivot: (px, 35)) { p in
            p.shade(Pen.circle(x, 30, 9.5), mouseFur, gloss: false)
            p.fill(Pen.circle(x, 30, 5.8), mousePink)
        })
    }
    parts.append(PartSpec(name: "head", role: "HEAD", parent: "body", pivot: (50, 44)) { p in
        p.shade(Pen.blob([(50, 13), (60, 22), (64.5, 35), (59, 46), (50, 48.5), (41, 46), (35.5, 35), (40, 22)]), mouseFur)
        for (x0, y0, x1, y1) in [(45, 21, 33, 17), (45, 23, 32, 23), (55, 21, 67, 17), (55, 23, 68, 23)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            let m = CGMutablePath(); m.move(to: CGPoint(x: x0, y: y0)); m.addLine(to: CGPoint(x: x1, y: y1))
            p.stroke(m, RGB.ink.alpha(0.55), width: 1.2)
        }
        p.shade(Pen.circle(50, 15, 3.2), mousePink, gloss: false, lineWidth: 2)
        p.eye(44, 32, 4.4)
        p.eye(56, 32, 4.4)
    })
    return RigSpec(name: "mouse", pxPerUnit: 0.8, parts: parts)
}
