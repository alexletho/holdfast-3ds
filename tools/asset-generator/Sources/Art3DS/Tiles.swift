// The board's other pieces, drawn from scratch for the 3DS and split into parts for the puppet system (see
// Rig.swift): the raw tiles. Design space: 100 units per board cell.
import CoreGraphics
import Foundation
import HoldfastCore
import HoldfastArt

// MARK: - Yarn (the Tower Cat's raw tile)

private let yarnRed = RGB(0xEE6A45)

func yarnRig() -> RigSpec {
    var parts: [PartSpec] = []
    parts.append(PartSpec(name: "shadow", role: "SHADOW", parent: nil, pivot: (50, 86)) { p in
        p.fill(Pen.ellipse(50, 86, 29, 6.5), RGB.ink.alpha(0.22))
    })
    parts.append(PartSpec(name: "thread", role: "THREAD", parent: "ball", pivot: (30, 72)) { p in
        let m = CGMutablePath()
        m.move(to: CGPoint(x: 31, y: 71)); m.addCurve(to: CGPoint(x: 13, y: 90), control1: CGPoint(x: 18, y: 74), control2: CGPoint(x: 6, y: 84))
        m.addQuadCurve(to: CGPoint(x: 27, y: 92), control: CGPoint(x: 21, y: 97))
        p.stroke(m, .ink, width: 6.5)
        p.stroke(m, yarnRed.darker(0.08), width: 3.4)
    })
    parts.append(PartSpec(name: "ball", role: "BALL", parent: nil, pivot: (50, 85)) { p in
        // Knitting needles behind the ball.
        p.limb([(40, 58), (82, 14)], RGB(0xE8C48A), width: 3.2, curved: false)
        p.limb([(46, 60), (90, 26)], RGB(0xE8C48A), width: 3.2, curved: false)
        p.shade(Pen.circle(83, 13, 4), RGB(0x6FC3E8), gloss: false, lineWidth: 2.2)
        p.shade(Pen.circle(91, 25, 4), RGB(0x6FC3E8), gloss: false, lineWidth: 2.2)
        let ball = Pen.circle(50, 54, 31)
        p.shade(ball, yarnRed, outline: false)
        p.ctx.saveGState(); p.ctx.addPath(ball); p.ctx.clip()
        for (cx, cy, r) in [(20.0, 40.0, 34.0), (24.0, 46.0, 40.0), (82.0, 72.0, 30.0), (86.0, 66.0, 38.0), (50.0, 100.0, 34.0)] as [(CGFloat, CGFloat, CGFloat)] {
            p.stroke(Pen.circle(cx, cy, r), yarnRed.darker(0.28), width: 2.6)
        }
        p.ctx.restoreGState()
        p.fill(Pen.ellipse(40, 40, 9, 5.5), RGB.white.alpha(0.35))
        p.stroke(ball, width: 4.5)
    })
    return RigSpec(name: "yarn", pxPerUnit: 0.64, parts: parts)
}
