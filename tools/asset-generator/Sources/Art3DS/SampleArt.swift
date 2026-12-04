// The milestone 2 art sample, drawn from scratch for the 3DS: the Tower Cat at levels I-IV, the Mouse and the
// Yarn tile, each split into parts for the puppet system (see Rig.swift). Design space: 100 units per board cell.
import CoreGraphics
import Foundation
import HoldfastCore
import HoldfastArt

private let fur = RGB(0xF7A048), furDark = RGB(0xD06A26), cream = RGB(0xFFF1DA), pink = RGB(0xF58BA0)

/// Draws with the context moved by (dx, dy) design units.
private func shifted(_ p: Pen, _ dx: CGFloat, _ dy: CGFloat, _ body: () -> Void) {
    p.ctx.saveGState(); p.ctx.translateBy(x: dx, y: dy); body(); p.ctx.restoreGState()
}

private func radialGlow(_ p: Pen, _ x: CGFloat, _ y: CGFloat, _ r: CGFloat, _ c: RGB, _ a: CGFloat) {
    let g = CGGradient(colorsSpace: CGColorSpace(name: CGColorSpace.sRGB), colors: [c.alpha(a).cgColor, c.alpha(0).cgColor] as CFArray, locations: [0, 1])!
    p.ctx.drawRadialGradient(g, startCenter: CGPoint(x: x, y: y), startRadius: 0, endCenter: CGPoint(x: x, y: y), endRadius: r, options: [])
}

// MARK: - Tower Cat

/// The cat sits 5 units higher than its drawing coordinates, so its paws clear the level stars.
private let catDY: CGFloat = -5

private func catPart(_ name: String, _ role: String, _ parent: String?, _ pivot: (CGFloat, CGFloat), _ draw: @escaping (Pen) -> Void) -> PartSpec {
    PartSpec(name: name, role: role, parent: parent, pivot: (pivot.0, pivot.1 + catDY)) { p in shifted(p, 0, catDY) { draw(p) } }
}

private func card(_ tier: Int, _ p: Pen) {
    let fam = ArtPalette.family(.sentry)
    let fill: [CGFloat] = [0, 0.72, 0.5, 0.28, 0.1]
    p.shade(Pen.rect(4, 4, 92, 92, r: 16), fam.lighter(fill[tier]), gloss: tier >= 3, lineWidth: 5)
    let edge = tier == 1 ? fam.lighter(0.35) : tier == 2 ? fam : fam.darker(0.25)
    p.stroke(Pen.rect(9, 9, 82, 82, r: 12), edge, width: tier >= 3 ? 7 : 5)
    if tier >= 4 { p.stroke(Pen.rect(13, 13, 74, 74, r: 9), RGB(0xFFD54F), width: 3) }   // gold inner trim
    shifted(p, 0, 0) {
        p.ctx.saveGState(); p.ctx.translateBy(x: 68, y: 4); p.ctx.scaleBy(x: 0.28, y: 0.28)
        CatArt.badge(.sentry, p)
        p.ctx.restoreGState()
    }
    p.fill(Pen.ellipse(50, 84, 25, 5.5), RGB.ink.alpha(0.2))   // the cat's shadow
}

private func star(_ tier: Int, _ i: Int, _ p: Pen) {
    let x = 50 + CGFloat(i) * 15 - CGFloat(tier - 1) * 7.5
    p.shade(Pen.star(x, 91, points: 4, outer: 8.5, inner: 3.6, rotation: 0), ArtPalette.tier(tier).lighter(0.25), gloss: false, lineWidth: 2.2)
}

private func scarfColor(_ tier: Int) -> RGB { [RGB(0xE2453C), RGB(0xE2453C), RGB(0xE2453C), RGB(0x3F7FE0), RGB(0x8E5BE8)][tier] }

private func turret(_ gold: Bool, _ p: Pen) {
    let stone = gold ? RGB(0xFFCB45) : RGB(0xB9B3CB)
    p.limb([(50, 16), (50, 4)], RGB(0x8A6A4A), width: 1.6, curved: false)                  // flag pole
    p.shade(Pen.poly([(51, 4), (62, 7.5), (51, 11)]), gold ? RGB(0x9B5CF0) : furDark, gloss: false, lineWidth: 2.5)
    let t = Pen.poly([(38, 33), (38, 15), (43, 15), (43, 19), (47.5, 19), (47.5, 15), (52.5, 15), (52.5, 19), (57, 19), (57, 15), (62, 15), (62, 33)])
    p.shade(t, stone, lineWidth: 3.5)
    for (x0, x1, y) in [(39.5, 60.5, 24.0), (39.5, 60.5, 29.0)] as [(CGFloat, CGFloat, CGFloat)] {
        let m = CGMutablePath(); m.move(to: CGPoint(x: x0, y: y)); m.addLine(to: CGPoint(x: x1, y: y))
        p.stroke(m, stone.darker(0.3), width: 1.5)
    }
    if gold {
        p.shade(Pen.circle(50, 26.5, 3.6), RGB(0xB86BFF), gloss: true, lineWidth: 2)
    } else {
        let m = CGMutablePath(); m.move(to: CGPoint(x: 50, y: 24)); m.addLine(to: CGPoint(x: 50, y: 29))
        p.stroke(m, stone.darker(0.3), width: 1.5)
    }
    p.shade(Pen.ellipse(50, 33, 14, 3.2), stone.darker(0.2), gloss: false, lineWidth: 3)
}

func towerCatRig(_ tier: Int) -> RigSpec {
    var parts: [PartSpec] = []
    if tier >= 4 {
        parts.append(PartSpec(name: "glow", role: "GLOW", parent: nil, pivot: (50, 50)) { p in radialGlow(p, 50, 50, 66, RGB(0xFFD54F), 0.75) })
    }
    parts.append(PartSpec(name: "card", role: "CARD", parent: nil, pivot: (50, 96)) { p in card(tier, p) })
    for i in 0..<tier {
        parts.append(PartSpec(name: "star\(i + 1)", role: "STAR\(i + 1)", parent: "card", pivot: (50 + CGFloat(i) * 15 - CGFloat(tier - 1) * 7.5, 91)) { p in star(tier, i, p) })
    }
    parts.append(catPart("tail", "TAIL", "body", (66, 84)) { p in
        p.limb([(64, 84), (88, 86), (85, 64)], fur, width: 9)
        p.shade(Pen.circle(85, 63, 5.2), furDark, gloss: false, lineWidth: 3)
    })
    parts.append(catPart("body", "BODY", nil, (50, 88)) { p in
        p.shade(Pen.blob([(30, 90), (27, 74), (35, 61), (50, 57), (65, 61), (73, 74), (70, 90)]), fur)
        p.fill(Pen.ellipse(50, 78, 11, 9.5), cream)
        for (x0, y0, x1, y1) in [(30.5, 72, 36, 70.5), (30, 78, 35.5, 77), (69.5, 72, 64, 70.5), (70, 78, 64.5, 77)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            let m = CGMutablePath(); m.move(to: CGPoint(x: x0, y: y0)); m.addLine(to: CGPoint(x: x1, y: y1))
            p.stroke(m, furDark, width: 3)
        }
    })
    for (side, x) in [("l", 39.0), ("r", 61.0)] as [(String, CGFloat)] {
        let dir: CGFloat = side == "l" ? -1 : 1
        parts.append(catPart("arm_\(side)", side == "l" ? "PAW_L" : "PAW_R", "body", (x, 70)) { p in
            p.limb([(x, 70), (x + dir * 2, 79), (x, 86)], fur, width: 8)
            p.shade(Pen.ellipse(x, 88, 6.2, 4.6), cream, gloss: false, lineWidth: 3)
        })
    }
    for (side, pts, inner, pivot) in [("l", [(27.0, 40.0), (29.0, 17.0), (45.0, 27.0)], [(31.0, 35.0), (32.0, 23.0), (40.5, 28.5)], (36.0, 33.0)),
                                      ("r", [(73.0, 40.0), (71.0, 17.0), (55.0, 27.0)], [(69.0, 35.0), (68.0, 23.0), (59.5, 28.5)], (64.0, 33.0))]
        as [(String, [(CGFloat, CGFloat)], [(CGFloat, CGFloat)], (CGFloat, CGFloat))] {
        parts.append(catPart("ear_\(side)", side == "l" ? "EAR_L" : "EAR_R", "head", pivot) { p in
            p.shade(Pen.blob(pts), fur, gloss: false)
            p.fill(Pen.poly(inner), pink)
        })
    }
    parts.append(catPart("head", "HEAD", "body", (50, 64)) { p in
        p.shade(Pen.blob([(50, 23), (67, 26), (76, 40), (75, 54), (65, 65), (50, 67), (35, 65), (25, 54), (24, 40), (33, 26)]), fur)
        for (x0, y0, x1, y1) in [(50, 27, 50, 33.5), (44, 28.5, 45, 33.5), (56, 28.5, 55, 33.5)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            let m = CGMutablePath(); m.move(to: CGPoint(x: x0, y: y0)); m.addLine(to: CGPoint(x: x1, y: y1))
            p.stroke(m, furDark, width: 3)
        }
        p.fill(Pen.circle(34.5, 54, 4.2), pink.alpha(0.45))
        p.fill(Pen.circle(65.5, 54, 4.2), pink.alpha(0.45))
        p.fill(Pen.ellipse(45, 57, 6.2, 4.6), cream)
        p.fill(Pen.ellipse(55, 57, 6.2, 4.6), cream)
        p.shade(Pen.poly([(46.5, 52), (53.5, 52), (50, 55.5)]), pink, gloss: false, lineWidth: 1.8)
        let m = CGMutablePath()
        m.move(to: CGPoint(x: 45.5, y: 57.5)); m.addQuadCurve(to: CGPoint(x: 50, y: 57.5), control: CGPoint(x: 47.7, y: 60.5))
        m.addQuadCurve(to: CGPoint(x: 54.5, y: 57.5), control: CGPoint(x: 52.3, y: 60.5))
        p.stroke(m, width: 1.8)
    })
    parts.append(catPart("eyes", "EYES", "head", (50, 45)) { p in
        for x in [41.5, 58.5] as [CGFloat] {
            p.fill(Pen.ellipse(x, 45, 5.4, 6.6), .ink)
            p.fill(Pen.circle(x - 1.8, 42.2, 2.2), .white)
            p.fill(Pen.circle(x + 1.6, 48, 1.1), .white)
        }
    })
    parts.append(catPart("eyes_shut", "EYES_SHUT", "head", (50, 45)) { p in
        for x in [41.5, 58.5] as [CGFloat] {
            let m = CGMutablePath(); m.move(to: CGPoint(x: x - 5.5, y: 45.5)); m.addQuadCurve(to: CGPoint(x: x + 5.5, y: 45.5), control: CGPoint(x: x, y: 49.5))
            p.stroke(m, width: 3)
        }
    })
    if tier >= 2 {   // in front of the chin
        parts.append(catPart("scarf", "SCARF", "body", (50, 67)) { p in
            let c = scarfColor(tier)
            p.shade(Pen.poly([(57, 69), (66, 80), (60, 82.5), (53, 71)]), c.darker(0.12), gloss: false, lineWidth: 3)
            p.shade(Pen.rect(33, 62.5, 34, 8.5, r: 4.25), c, lineWidth: 3.5)
            if tier >= 4 { p.dots([(40, 66.75), (50, 66.75), (60, 66.75)], r: 1.6, RGB(0xFFD54F)) }
        })
    }
    if tier >= 3 {
        parts.append(catPart("hat", "HAT", "head", (50, 33)) { p in shifted(p, 0, 2.5) { turret(tier >= 4, p) } })
    }
    return RigSpec(name: "tower\(tier)", pxPerUnit: 0.64, parts: parts)
}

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

func sampleRigs() -> [RigSpec] { (1...4).map(towerCatRig) + [mouseRig(), yarnRig()] }
