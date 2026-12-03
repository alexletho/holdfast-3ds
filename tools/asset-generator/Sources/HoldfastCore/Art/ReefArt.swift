import CoreGraphics

/// Reef Watch: sea friends defend an island from the deep.
enum ReefArt {
    static func piece(_ k: Kind, built: Bool, _ p: Pen) {
        switch (k, built) {
        case (.sentry, false): shell(p)
        case (.launcher, false): coral(p)
        case (.lancer, false): driftbone(p)
        case (.frost, false): bubbles(p)
        case (.cache, false): oyster(p)
        case (.sentry, true): puffer(p)
        case (.launcher, true): dolphin(p)
        case (.lancer, true): trident(p)
        case (.frost, true): jelly(p)
        case (.cache, true): chest(p)
        }
    }

    // MARK: Raw

    static func shell(_ p: Pen) {
        p.groundShadow(50, 82, 28)
        let fan = CGMutablePath()
        fan.move(to: CGPoint(x: 50, y: 80))
        fan.addLine(to: CGPoint(x: 18, y: 44))
        fan.addQuadCurve(to: CGPoint(x: 82, y: 44), control: CGPoint(x: 50, y: 4))
        fan.closeSubpath()
        p.shade(fan, RGB(0xF9C5A6))
        for x in [30.0, 42.0, 58.0, 70.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 50, y: 78)); m.addLine(to: CGPoint(x: x, y: 26 + abs(x - 50) * 0.5))
            p.stroke(m, RGB(0xD98A6A), width: 2.5)
        }
        p.shade(Pen.rect(40, 74, 20, 10, r: 4), RGB(0xF9C5A6), gloss: false, lineWidth: 3)
    }

    static func coral(_ p: Pen) {
        let c = RGB(0xFF7A8C)
        p.groundShadow(50, 88, 24)
        p.limb([(50, 88), (50, 50), (34, 22)], c, width: 8)
        p.limb([(50, 66), (66, 52), (70, 26)], c, width: 7)
        p.limb([(46, 52), (28, 46), (22, 34)], c, width: 6)
        for (x, y) in [(34.0, 22.0), (70.0, 26.0), (22.0, 34.0)] as [(CGFloat, CGFloat)] {
            p.shade(Pen.circle(x, y, 6), c.lighter(0.2), gloss: false, lineWidth: 3)
        }
    }

    static func driftbone(_ p: Pen) {
        p.groundShadow(50, 80, 32)
        let c = RGB(0xF3EAD2)
        let bone = Pen.rotated(Pen.rect(24, 44, 52, 14, r: 7), by: -0.6, around: (50, 51))
        for (x, y) in [(28.0, 72.0), (20.0, 62.0), (72.0, 38.0), (80.0, 28.0)] as [(CGFloat, CGFloat)] {
            p.shade(Pen.circle(x, y, 9), c)
        }
        p.shade(bone, c)
    }

    static func bubbles(_ p: Pen) {
        for (x, y, r) in [(40.0, 60.0, 20.0), (66.0, 40.0, 13.0), (62.0, 72.0, 9.0), (34.0, 26.0, 8.0)] as [(CGFloat, CGFloat, CGFloat)] {
            p.shade(Pen.circle(x, y, r), RGB(0x9EE6FF, 0.75), gloss: false, lineWidth: 3.5)
            p.fill(Pen.leaf(x - r * 0.55, y - r * 0.1, x - r * 0.1, y - r * 0.6, width: r * 0.14), RGB.white.alpha(0.9))
        }
    }

    static func oyster(_ p: Pen) {
        p.groundShadow(50, 82, 30)
        p.shade(Pen.blob([(16, 62), (24, 44), (50, 36), (76, 44), (84, 62), (50, 78)]), RGB(0x9C8FB8))
        p.shade(Pen.circle(50, 46, 10), RGB(0xFFF6F0))
        p.shade(Pen.blob([(16, 56), (26, 40), (50, 26), (74, 40), (84, 56), (50, 48)]), RGB(0xB3A6CF))
    }

    // MARK: Built

    static func puffer(_ p: Pen) {
        let c = RGB(0xFFD15C)
        // Spikes all around: it hits everything nearby.
        p.shade(Pen.star(50, 48, points: 14, outer: 44, inner: 32), c.darker(0.15), gloss: false, lineWidth: 3.5)
        p.shade(Pen.circle(50, 48, 32), c)
        p.fill(Pen.ellipse(50, 62, 20, 12), RGB(0xFFF1C2))
        p.eye(39, 40, 7)
        p.eye(61, 40, 7)
        p.shade(Pen.ellipse(50, 58, 5, 4), RGB(0xE86A5C), gloss: false, lineWidth: 3)
    }

    static func dolphin(_ p: Pen) {
        let c = RGB(0x4C9FE0)
        p.groundShadow(50, 80, 40)
        p.shade(Pen.poly([(82, 46), (98, 30), (94, 52), (98, 72), (82, 58)]), c.darker(0.1))
        p.shade(Pen.poly([(44, 36), (56, 18), (62, 38)]), c.darker(0.1))
        p.shade(Pen.blob([(4, 54), (20, 38), (50, 32), (84, 42), (88, 54), (60, 64), (24, 64)]), c)
        p.fill(Pen.blob([(14, 58), (40, 56), (70, 58), (40, 64)]), RGB(0xD7EEFF))
        p.eye(26, 46, 4.5)
        // Water jets both ways: it shoots along its row.
        p.shade(Pen.circle(2, 70, 4), RGB(0x9EE6FF), gloss: false, lineWidth: 2)
        p.shade(Pen.circle(98, 84, 4), RGB(0x9EE6FF), gloss: false, lineWidth: 2)
    }

    static func trident(_ p: Pen) {
        let gold = RGB(0xF7C531)
        p.groundShadow(50, 92, 20)
        p.shade(Pen.rect(45, 30, 10, 62, r: 5), gold)
        p.shade(Pen.rect(26, 28, 48, 10, r: 5), gold)
        for x in [30.0, 50.0, 70.0] as [CGFloat] {
            p.shade(Pen.poly([(x - 6, 30), (x, CGFloat(x == 50 ? 4 : 10)), (x + 6, 30)]), gold.lighter(0.1))
        }
        p.shade(Pen.circle(50, 60, 6), RGB(0x4CC3F0), gloss: false, lineWidth: 3)
    }

    static func jelly(_ p: Pen) {
        let c = RGB(0xD58BF5)
        for (i, x) in [32.0, 44.0, 56.0, 68.0].enumerated() {
            let sway: CGFloat = i % 2 == 0 ? 6 : -6
            p.limb([(CGFloat(x), 50), (CGFloat(x) + sway, 70), (CGFloat(x) - sway * 0.5, 92)], c.lighter(0.25), width: 3.5)
        }
        let dome = CGMutablePath()
        dome.move(to: CGPoint(x: 16, y: 54))
        dome.addCurve(to: CGPoint(x: 84, y: 54), control1: CGPoint(x: 16, y: 4), control2: CGPoint(x: 84, y: 4))
        dome.addQuadCurve(to: CGPoint(x: 16, y: 54), control: CGPoint(x: 50, y: 64))
        p.shade(dome, c.alpha(0.92))
        p.dots([(36, 34), (60, 28), (52, 44)], r: 3.5, RGB.white.alpha(0.6))
    }

    static func chest(_ p: Pen) {
        let wood = RGB(0xA0623A), band = RGB(0xF7C531)
        p.groundShadow(50, 88, 38)
        p.shade(Pen.rect(14, 22, 72, 26, r: 10), wood.lighter(0.1))
        for x in [30.0, 66.0] as [CGFloat] { p.fill(Pen.rect(x, 22, 6, 26), band) }
        p.stroke(Pen.rect(14, 22, 72, 26, r: 10))
        p.dots([(34, 50), (48, 47), (62, 50), (42, 52), (56, 53)], r: 6, band.lighter(0.15))
        p.shade(Pen.rect(14, 50, 72, 36, r: 6), wood)
        for x in [30.0, 66.0] as [CGFloat] { p.fill(Pen.rect(x, 50, 6, 36), band) }
        p.shade(Pen.rect(43, 58, 14, 14, r: 3), band, gloss: false, lineWidth: 3)
        p.stroke(Pen.rect(14, 50, 72, 36, r: 6))
        p.shade(Pen.star(84, 18, points: 4, outer: 9, inner: 3.5, rotation: 0), RGB(0xFFF3B0), gloss: false, lineWidth: 2.5)
    }

    // MARK: Enemies (facing up)

    static func enemy(_ t: EnemyType, _ p: Pen) {
        switch t {
        case .grunt: shrimp(p)
        case .runner: fish(p)
        case .brute: lobster(p)
        case .boss: shark(p)
        }
    }

    static func shrimp(_ p: Pen) {
        let c = RGB(0xFF8C69)
        p.limb([(44, 24), (30, 8), (18, 6)], .ink, width: 1.4)
        p.limb([(56, 24), (70, 8), (82, 6)], .ink, width: 1.4)
        p.shade(Pen.poly([(40, 92), (50, 80), (60, 92)]), c.darker(0.1))
        for (y, r) in [(76.0, 10.0), (63.0, 12.0), (49.0, 14.0)] as [(CGFloat, CGFloat)] {
            p.shade(Pen.ellipse(50, y, r + 2, r), c)
        }
        p.shade(Pen.ellipse(50, 32, 14, 13), c.lighter(0.1))
        p.eye(44, 28, 4.5)
        p.eye(56, 28, 4.5)
    }

    static func fish(_ p: Pen) {
        let c = RGB(0x3FB6C9)
        p.shade(Pen.poly([(50, 76), (32, 96), (68, 96)]), RGB(0xFFB13B))
        p.shade(Pen.leaf(50, 8, 50, 84, width: 17), c)
        p.shade(Pen.poly([(34, 50), (20, 62), (36, 60)]), RGB(0xFFB13B), gloss: false, lineWidth: 3)
        p.shade(Pen.poly([(66, 50), (80, 62), (64, 60)]), RGB(0xFFB13B), gloss: false, lineWidth: 3)
        for y in [44.0, 56.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 40, y: y)); m.addQuadCurve(to: CGPoint(x: 60, y: y), control: CGPoint(x: 50, y: y + 6))
            p.stroke(m, c.darker(0.25), width: 2.5)
        }
        p.eye(43, 26, 4.5, angry: true)
        p.eye(57, 26, 4.5, angry: true)
    }

    static func lobster(_ p: Pen) {
        let c = RGB(0xDB4A33)
        p.limb([(40, 44), (24, 30), (22, 18)], c.darker(0.1), width: 4)
        p.limb([(60, 44), (76, 30), (78, 18)], c.darker(0.1), width: 4)
        for side in [-1.0, 1.0] as [CGFloat] {
            let x = 50 + side * 28
            p.shade(Pen.blob([(x - 12, 18), (x - 6, 2), (x, 12), (x + 6, 2), (x + 12, 18), (x, 24)]), c.lighter(0.08))
        }
        p.shade(Pen.poly([(36, 96), (50, 84), (64, 96)]), c.darker(0.1))
        p.shade(Pen.ellipse(50, 74, 14, 14), c)
        p.shade(Pen.ellipse(50, 50, 20, 20), c)
        p.fill(Pen.ellipse(44, 44, 6, 8), RGB.white.alpha(0.25))
        p.eye(43, 34, 4.5, angry: true)
        p.eye(57, 34, 4.5, angry: true)
    }

    static func shark(_ p: Pen) {
        let c = RGB(0x7393AC)
        p.shade(Pen.poly([(50, 80), (30, 98), (70, 98)]), c.darker(0.1))
        p.shade(Pen.poly([(34, 46), (8, 64), (36, 60)]), c.darker(0.1))
        p.shade(Pen.poly([(66, 46), (92, 64), (64, 60)]), c.darker(0.1))
        p.shade(Pen.leaf(50, 4, 50, 88, width: 22), c)
        p.fill(Pen.leaf(50, 18, 50, 80, width: 10), RGB(0xDCE6EE))
        p.shade(Pen.leaf(50, 40, 50, 64, width: 4), c.darker(0.2), gloss: false, lineWidth: 3)
        p.eye(41, 22, 5, angry: true)
        p.eye(59, 22, 5, angry: true)
    }

    // MARK: Ground & base

    static func ground(alt: Bool, _ p: Pen) {
        let sand = alt ? RGB(0xEBCF92) : RGB(0xF2D9A0)
        p.fill(Pen.rect(0, 0, 100, 100), sand)
        for y in [30.0, 66.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 10, y: y)); m.addQuadCurve(to: CGPoint(x: 90, y: y), control: CGPoint(x: 50, y: y - 8))
            p.stroke(m, sand.darker(0.12), width: 2.5)
        }
        p.dots(alt ? [(76, 80)] : [(24, 82)], r: 2.5, RGB(0xF7A8B8))
    }

    static func base(_ p: Pen) {
        p.shade(Pen.rect(4, 10, 692, 86, r: 16), RGB(0x8FD18A), gloss: false, lineWidth: 5)
        p.fill(Pen.rect(10, 70, 680, 22, r: 10), RGB(0xF2D9A0))
        for i in 0..<7 {
            let x = CGFloat(50 + i * 100)
            if i % 2 == 0 {
                p.limb([(x, 80), (x + 4, 50), (x - 2, 30)], RGB(0x9A6A44), width: 5)
                for a in [-2.6, -1.9, -1.2, -0.5] as [CGFloat] {
                    p.shade(Pen.leaf(x - 2, 30, x - 2 + cos(a) * 26, 30 + sin(a) * 16 + 14, width: 5), RGB(0x4CAF50), gloss: false, lineWidth: 3)
                }
            } else {
                p.shade(Pen.rect(x - 18, 50, 36, 28, r: 4), RGB(0xD09254), gloss: false, lineWidth: 3)
                p.shade(Pen.poly([(x - 26, 52), (x, 30), (x + 26, 52)]), RGB(0xE8C26A), gloss: false, lineWidth: 3)
                p.fill(Pen.rect(x - 6, 62, 12, 16, r: 3), RGB(0x6A3F22))
            }
        }
    }
}

extension ReefArt {
    /// Reef wall: sandstone blocks topped with coral and seaweed.
    static func wallPiece(_ k: WallKind, _ p: Pen) {
        let stone = RGB(0xCDB78C)
        p.fill(Pen.rect(0, 10, 100, 90), stone)
        for (x, y, w) in [(4.0, 30.0, 30.0), (40.0, 22.0, 34.0), (70.0, 44.0, 28.0), (10.0, 66.0, 34.0), (52.0, 74.0, 38.0)] as [(CGFloat, CGFloat, CGFloat)] {
            p.fill(Pen.rect(x, y, w, 16, r: 6), stone.darker(0.1))
        }
        switch k {
        case .wall:
            p.shade(Pen.star(50, 56, points: 5, outer: 18, inner: 8, rotation: -.pi / 2), RGB(0xFF8C69), gloss: false, lineWidth: 3.5)
            p.dots([(50, 50), (44, 58), (56, 58)], r: 1.8, RGB(0xFFE0D0))
        case .window:
            let hole = Pen.ellipse(50, 56, 28, 31)
            p.punch(hole)
            p.fill(hole, RGB(0x4CC3F0, 0.25))
            p.fill(Pen.leaf(32, 66, 38, 40, width: 3), RGB.white.alpha(0.45))
            p.stroke(hole, RGB(0xF9C5A6), width: 7)
            p.stroke(hole, .ink, width: 2)
        case .door:
            let arch = CGMutablePath()
            arch.move(to: CGPoint(x: 22, y: 98))
            arch.addLine(to: CGPoint(x: 22, y: 50))
            arch.addArc(center: CGPoint(x: 50, y: 50), radius: 28, startAngle: .pi, endAngle: 0, clockwise: false)
            arch.addLine(to: CGPoint(x: 78, y: 98))
            arch.closeSubpath()
            p.punch(arch)
            p.fill(Pen.rect(22, 22, 56, 14, r: 6), RGB(0x2A2140, 0.2))
            p.stroke(arch, stone.darker(0.35), width: 7)
            p.stroke(arch, .ink, width: 2)
        }
        p.shade(Pen.rect(-2, 0, 104, 16, r: 6), RGB(0x8FD18A), gloss: false, lineWidth: 3.5)
        p.dots([(16, 4), (44, 3), (72, 5)], r: 4, RGB(0xFF7A8C))
    }

    /// Captain Shelly, an old sea turtle.
    static func guide(talking: Bool, _ p: Pen) {
        let green = RGB(0x7CC46A)
        p.shade(Pen.ellipse(50, 96, 40, 22), RGB(0x8A6B3A))
        p.dots([(34, 90), (50, 86), (66, 90)], r: 6, RGB(0xA9884F))
        p.shade(Pen.rect(40, 62, 20, 22, r: 8), green.darker(0.1))
        p.shade(Pen.ellipse(50, 48, 26, 22), green)
        p.eye(41, 46, 6)
        p.eye(59, 46, 6)
        p.fill(Pen.ellipse(34, 56, 5, 3), RGB(0xF28A8A, 0.5))
        p.fill(Pen.ellipse(66, 56, 5, 3), RGB(0xF28A8A, 0.5))
        p.mouth(50, 59, width: 14, open: talking)
        // Captain's hat.
        p.shade(Pen.ellipse(50, 28, 30, 7), RGB(0x1E2A4A))
        p.shade(Pen.blob([(28, 28), (30, 12), (50, 8), (70, 12), (72, 28)]), RGB(0xF3F3F3))
        p.fill(Pen.rect(29, 20, 42, 6), RGB(0x1E2A4A))
        p.shade(Pen.circle(50, 15, 4.5), RGB(0xF7C531), gloss: false, lineWidth: 2.5)
    }
}
