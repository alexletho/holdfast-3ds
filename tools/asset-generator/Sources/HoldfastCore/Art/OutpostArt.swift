import CoreGraphics

/// Star Outpost: station tech against an alien swarm.
enum OutpostArt {
    static let steel = RGB(0xA3AFC6)
    static let neon = RGB(0x4FE3FF)

    static func piece(_ k: Kind, built: Bool, _ p: Pen) {
        switch (k, built) {
        case (.sentry, false): cell(p)
        case (.launcher, false): nut(p)
        case (.lancer, false): crystal(p)
        case (.frost, false): iceCube(p)
        case (.cache, false): credit(p)
        case (.sentry, true): pulseDish(p)
        case (.launcher, true): rocketRack(p)
        case (.lancer, true): beamLance(p)
        case (.frost, true): gravityWell(p)
        case (.cache, true): crate(p)
        }
    }

    // MARK: Raw

    static func cell(_ p: Pen) {
        p.groundShadow(50, 84, 22)
        p.shade(Pen.rect(43, 16, 14, 10, r: 3), steel)
        p.shade(Pen.rect(32, 24, 36, 58, r: 9), RGB(0x5FD86E))
        p.fill(Pen.poly([(54, 34), (40, 56), (50, 56), (46, 74), (62, 48), (52, 48)]), .white)
    }

    static func nut(_ p: Pen) {
        p.groundShadow(50, 82, 26)
        var pts: [(CGFloat, CGFloat)] = []
        for i in 0..<6 { let a = CGFloat(i) * .pi / 3; pts.append((50 + cos(a) * 30, 50 + sin(a) * 30)) }
        p.shade(Pen.poly(pts), steel)
        p.shade(Pen.circle(50, 50, 12), RGB(0x3B4566), gloss: false)
        p.fill(Pen.circle(46, 46, 4), RGB.white.alpha(0.3))
    }

    static func crystal(_ p: Pen) {
        p.groundShadow(50, 88, 22)
        let gem = Pen.poly([(50, 10), (72, 34), (62, 84), (38, 84), (28, 34)])
        p.shade(gem, RGB(0xA98CFF))
        let facets = CGMutablePath()
        facets.move(to: CGPoint(x: 28, y: 34)); facets.addLine(to: CGPoint(x: 72, y: 34))
        facets.move(to: CGPoint(x: 50, y: 10)); facets.addLine(to: CGPoint(x: 42, y: 34)); facets.addLine(to: CGPoint(x: 50, y: 84))
        facets.move(to: CGPoint(x: 50, y: 10)); facets.addLine(to: CGPoint(x: 58, y: 34)); facets.addLine(to: CGPoint(x: 50, y: 84))
        p.stroke(facets, RGB(0x6E52C9), width: 2.5)
        p.stroke(gem)
    }

    static func iceCube(_ p: Pen) {
        p.groundShadow(50, 86, 28)
        let c = RGB(0x9BE8FF)
        p.shade(Pen.poly([(50, 18), (80, 32), (50, 46), (20, 32)]), c.lighter(0.3), gloss: false)
        p.shade(Pen.poly([(20, 32), (50, 46), (50, 84), (20, 70)]), c, gloss: false)
        p.shade(Pen.poly([(80, 32), (50, 46), (50, 84), (80, 70)]), c.darker(0.15), gloss: false)
        p.fill(Pen.leaf(28, 42, 32, 64, width: 2.5), RGB.white.alpha(0.8))
    }

    static func credit(_ p: Pen) {
        p.groundShadow(50, 84, 26)
        p.shade(Pen.circle(50, 50, 28), RGB(0xF7C531))
        p.stroke(Pen.circle(50, 50, 19), RGB(0xC48A14), width: 3)
        p.fill(Pen.poly([(50, 36), (60, 50), (50, 64), (40, 50)]), RGB(0xFFF1B0))
    }

    // MARK: Built

    static func pulseDish(_ p: Pen) {
        // Rings radiate in every direction: it hits all around.
        for r in [40.0, 32.0] as [CGFloat] {
            p.stroke(Pen.circle(50, 40, r), neon.alpha(0.55), width: 3)
        }
        p.shade(Pen.rect(42, 54, 16, 30, r: 4), steel.darker(0.1))
        p.shade(Pen.rect(30, 80, 40, 10, r: 4), steel)
        let dish = Pen.rotated(Pen.ellipse(50, 44, 28, 16), by: -0.25, around: (50, 44))
        p.shade(dish, RGB(0xDDE4F2))
        p.limb([(50, 46), (60, 28)], steel.darker(0.2), width: 3, curved: false)
        p.shade(Pen.circle(60, 26, 6), neon, gloss: false)
    }

    static func rocketRack(_ p: Pen) {
        p.groundShadow(50, 80, 40)
        func rocket(_ dir: CGFloat) {
            let tipX = 50 + dir * 46, baseX = 50 + dir * 28
            p.shade(Pen.poly([(baseX, 42), (tipX, 52), (baseX, 62)]), RGB(0xFF5A4E))
            p.shade(Pen.poly([(50 + dir * 8, 38), (50 + dir * 16, 30), (50 + dir * 22, 38)]), RGB(0xFF5A4E), gloss: false, lineWidth: 3)
        }
        rocket(-1); rocket(1)
        p.shade(Pen.rect(20, 40, 60, 24, r: 10), RGB(0xE7ECF5))
        p.fill(Pen.rect(30, 48, 40, 8, r: 4), RGB(0x3B4566))
        p.dots([(38, 52), (50, 52), (62, 52)], r: 2.5, neon)
        p.shade(Pen.rect(40, 64, 20, 20, r: 4), steel.darker(0.1))
    }

    static func beamLance(_ p: Pen) {
        // Beam shoots straight up and down its column.
        p.fill(Pen.rect(45, 0, 10, 22, r: 5), neon.alpha(0.6))
        p.fill(Pen.rect(48, 0, 4, 22, r: 2), .white)
        p.groundShadow(50, 90, 24)
        p.shade(Pen.rect(36, 30, 28, 58, r: 8), RGB(0x7C6BD6))
        p.shade(Pen.rect(28, 76, 44, 14, r: 5), steel)
        p.shade(Pen.poly([(50, 14), (62, 30), (50, 40), (38, 30)]), neon)
        p.fill(Pen.rect(44, 46, 12, 4, r: 2), neon)
        p.fill(Pen.rect(44, 56, 12, 4, r: 2), neon)
    }

    static func gravityWell(_ p: Pen) {
        p.shade(Pen.ellipse(50, 56, 42, 30), RGB(0x6A4FD8), gloss: false)
        p.shade(Pen.ellipse(50, 56, 30, 21), RGB(0x8E6BFF), gloss: false, lineWidth: 3)
        p.shade(Pen.ellipse(50, 56, 17, 12), RGB(0x2A1E66), gloss: false, lineWidth: 3)
        for i in 0..<3 {
            let a = CGFloat(i) * 2 * .pi / 3
            let arm = CGMutablePath()
            arm.move(to: CGPoint(x: 50 + cos(a) * 38, y: 56 + sin(a) * 26))
            arm.addQuadCurve(to: CGPoint(x: 50 + cos(a + 1.6) * 12, y: 56 + sin(a + 1.6) * 8),
                             control: CGPoint(x: 50 + cos(a + 0.9) * 30, y: 56 + sin(a + 0.9) * 22))
            p.stroke(arm, neon.alpha(0.9), width: 3.5)
        }
        p.fill(Pen.circle(50, 56, 4), .white)
    }

    static func crate(_ p: Pen) {
        p.groundShadow(50, 88, 36)
        p.shade(Pen.rect(16, 30, 68, 56, r: 7), RGB(0xF2A33A))
        p.stroke(Pen.rect(24, 38, 52, 40, r: 4), RGB(0xA9631A), width: 3)
        let x = CGMutablePath()
        x.move(to: CGPoint(x: 26, y: 40)); x.addLine(to: CGPoint(x: 74, y: 76))
        x.move(to: CGPoint(x: 74, y: 40)); x.addLine(to: CGPoint(x: 26, y: 76))
        p.stroke(x, RGB(0xA9631A), width: 3)
        p.shade(Pen.rect(40, 24, 20, 10, r: 3), steel)
        p.shade(Pen.star(80, 22, points: 4, outer: 9, inner: 3.5, rotation: 0), RGB(0xFFF3B0), gloss: false, lineWidth: 2.5)
    }

    // MARK: Enemies (facing up)

    static func enemy(_ t: EnemyType, _ p: Pen) {
        switch t {
        case .grunt: blob(p)
        case .runner: comet(p)
        case .brute: robot(p)
        case .boss: ufo(p)
        }
    }

    static func blob(_ p: Pen) {
        let c = RGB(0xA65CF2)
        p.limb([(50, 28), (54, 12)], c.darker(0.2), width: 3)
        p.shade(Pen.circle(55, 10, 5), RGB(0x7DF08A), gloss: false)
        p.shade(Pen.blob([(22, 86), (18, 56), (32, 28), (50, 22), (68, 28), (82, 56), (78, 86), (64, 78), (50, 90), (36, 78)]), c)
        p.eye(50, 46, 11)
        p.fill(Pen.ellipse(50, 70, 8, 4), RGB(0x3B1466))
    }

    static func comet(_ p: Pen) {
        p.shade(Pen.leaf(50, 34, 50, 99, width: 24), RGB(0xFF5A2E), gloss: false)
        p.shade(Pen.leaf(50, 36, 50, 86, width: 14), RGB(0xFFB13B), gloss: false, lineWidth: 3)
        p.shade(Pen.circle(50, 34, 24), RGB(0xFFD34E))
        p.eye(41, 31, 6.5, angry: true)
        p.eye(59, 31, 6.5, angry: true)
    }

    static func robot(_ p: Pen) {
        let c = RGB(0x8E9AB4)
        p.shade(Pen.rect(18, 78, 22, 16, r: 4), RGB(0x3B4566))
        p.shade(Pen.rect(60, 78, 22, 16, r: 4), RGB(0x3B4566))
        p.shade(Pen.rect(10, 44, 14, 28, r: 6), c.darker(0.1))
        p.shade(Pen.rect(76, 44, 14, 28, r: 6), c.darker(0.1))
        p.shade(Pen.rect(22, 38, 56, 44, r: 9), c)
        p.dots([(28, 44), (72, 44), (28, 76), (72, 76)], r: 2.4, c.darker(0.4))
        p.shade(Pen.rect(40, 56, 20, 14, r: 3), RGB(0xFF5A4E), gloss: false, lineWidth: 3)
        p.limb([(50, 16), (50, 6)], .ink, width: 2)
        p.shade(Pen.circle(50, 6, 4), RGB(0xFF5A4E), gloss: false)
        p.shade(Pen.rect(32, 14, 36, 26, r: 7), c.lighter(0.1))
        p.shade(Pen.rect(37, 22, 26, 9, r: 4), neon, gloss: false, lineWidth: 3)
    }

    static func ufo(_ p: Pen) {
        p.shade(Pen.ellipse(50, 62, 46, 18), RGB(0x9AA3BE))
        p.shade(Pen.ellipse(50, 66, 34, 9), RGB(0x6A738F), gloss: false, lineWidth: 3)
        for (i, x) in [14.0, 30.0, 50.0, 70.0, 86.0].enumerated() {
            let y: CGFloat = i == 0 || i == 4 ? 60 : (i == 2 ? 74 : 71)
            p.shade(Pen.circle(CGFloat(x), y, 4.5), i % 2 == 0 ? RGB(0xFFD34E) : RGB(0xFF5FA2), gloss: false, lineWidth: 2.5)
        }
        p.shade(Pen.ellipse(50, 42, 24, 22), neon.alpha(0.9))
        p.shade(Pen.circle(50, 42, 12), RGB(0x7DF08A), gloss: false)
        p.eye(45, 40, 4, angry: true)
        p.eye(55, 40, 4, angry: true)
        p.fill(Pen.ellipse(38, 32, 6, 4), RGB.white.alpha(0.6))
    }

    // MARK: Ground & base

    static func ground(alt: Bool, _ p: Pen) {
        let c = alt ? RGB(0x2F3756) : RGB(0x363F61)
        p.fill(Pen.rect(0, 0, 100, 100), c)
        p.stroke(Pen.rect(6, 6, 88, 88, r: 6), c.lighter(0.08), width: 2.5)
        p.dots([(13, 13), (87, 13), (13, 87), (87, 87)], r: 2.4, c.lighter(0.2))
        if alt {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 6, y: 50)); m.addLine(to: CGPoint(x: 94, y: 50))
            p.stroke(m, c.darker(0.15), width: 2)
        }
    }

    static func base(_ p: Pen) {
        p.shade(Pen.rect(4, 10, 692, 86, r: 16), RGB(0x5C6790), gloss: false, lineWidth: 5)
        p.fill(Pen.rect(14, 18, 672, 10, r: 5), RGB(0x7A86B0))
        for i in 0..<7 {
            let x = CGFloat(50 + i * 100)
            p.shade(Pen.rect(x - 24, 38, 48, 30, r: 10), RGB(0x1E2440), gloss: false, lineWidth: 3)
            p.fill(Pen.rect(x - 18, 44, 36, 18, r: 7), (i % 2 == 0 ? RGB(0xFFD34E) : neon).alpha(0.85))
            p.fill(Pen.rect(x - 34, 80, 68, 6, r: 3), RGB(0xFF5A4E).alpha(i % 3 == 0 ? 1 : 0.5))
        }
    }
}

extension OutpostArt {
    /// Station hull: steel panels with a lit trim.
    static func wallPiece(_ k: WallKind, _ p: Pen) {
        let body = RGB(0x5C6790)
        p.fill(Pen.rect(0, 10, 100, 90), body)
        p.stroke(Pen.rect(6, 18, 88, 76, r: 6), body.lighter(0.1), width: 2.5)
        p.dots([(12, 24), (88, 24), (12, 88), (88, 88)], r: 2.4, body.lighter(0.3))
        switch k {
        case .wall:
            for y in [40.0, 50.0, 60.0] as [CGFloat] { p.fill(Pen.rect(30, y, 40, 5, r: 2.5), RGB(0x2A3150)) }
            p.shade(Pen.circle(50, 78, 5), RGB(0xFF5A4E), gloss: false, lineWidth: 2.5)
        case .window:
            let hole = Pen.circle(50, 54, 30)
            p.punch(hole)
            p.fill(hole, neon.alpha(0.18))
            p.fill(Pen.leaf(32, 66, 40, 38, width: 3), RGB.white.alpha(0.45))
            p.stroke(hole, steel, width: 8)
            p.stroke(hole, .ink, width: 2)
            for a in stride(from: 0.0, to: 2 * Double.pi, by: Double.pi / 4) {
                p.fill(Pen.circle(50 + cos(CGFloat(a)) * 30, 54 + sin(CGFloat(a)) * 30, 2), body.darker(0.3))
            }
        case .door:
            let hole = Pen.rect(22, 20, 56, 76, r: 8)
            p.punch(hole)
            p.fill(Pen.rect(22, 20, 56, 8, r: 3), RGB(0x2A2140, 0.3))
            // Hazard frame: it's an airlock.
            for i in 0..<5 {
                let y = CGFloat(22 + i * 15)
                p.fill(Pen.poly([(14, y), (22, y + 6), (22, y + 12), (14, y + 6)]), RGB(0xFFD34E))
                p.fill(Pen.poly([(86, y), (78, y + 6), (78, y + 12), (86, y + 6)]), RGB(0xFFD34E))
            }
            p.stroke(hole, RGB(0xFFD34E), width: 4)
            p.stroke(hole, .ink, width: 1.5)
        }
        p.shade(Pen.rect(-2, 0, 104, 16, r: 4), RGB(0x7A86B0), gloss: false, lineWidth: 3.5)
        p.fill(Pen.rect(10, 6, 80, 4, r: 2), neon.alpha(0.9))
    }

    /// Commander Bolt, the station robot.
    static func guide(talking: Bool, _ p: Pen) {
        p.shade(Pen.blob([(12, 100), (18, 80), (50, 74), (82, 80), (88, 100)]), RGB(0x3B4566))
        p.fill(Pen.rect(30, 84, 40, 5, r: 2), RGB(0xFFD34E))
        p.shade(Pen.rect(42, 66, 16, 12, r: 3), steel.darker(0.2))
        p.limb([(50, 22), (50, 8)], .ink, width: 2.5)
        p.shade(Pen.circle(50, 7, 5), RGB(0xFF5A4E), gloss: false)
        p.shade(Pen.rect(20, 20, 60, 50, r: 16), steel)
        p.shade(Pen.circle(18, 45, 7), steel.darker(0.15), gloss: false)
        p.shade(Pen.circle(82, 45, 7), steel.darker(0.15), gloss: false)
        p.shade(Pen.rect(28, 28, 44, 34, r: 10), RGB(0x1E2440), gloss: false, lineWidth: 3)
        p.fill(Pen.ellipse(40, 42, 5, 6), neon)
        p.fill(Pen.ellipse(60, 42, 5, 6), neon)
        if talking {
            p.fill(Pen.ellipse(50, 54, 7, 4.5), neon)
        } else {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 43, y: 53)); m.addQuadCurve(to: CGPoint(x: 57, y: 53), control: CGPoint(x: 50, y: 59))
            p.stroke(m, neon, width: 3)
        }
    }
}
