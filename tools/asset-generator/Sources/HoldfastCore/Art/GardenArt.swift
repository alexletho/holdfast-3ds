import CoreGraphics

/// Garden Keep: plants defend a greenhouse from bugs.
enum GardenArt {
    static let leafGreen = RGB(0x5DBB46)

    static func piece(_ k: Kind, built: Bool, _ p: Pen) {
        switch (k, built) {
        case (.sentry, false): sprout(p)
        case (.launcher, false): beans(p)
        case (.lancer, false): carrot(p)
        case (.frost, false): dew(p)
        case (.cache, false): berry(p)
        case (.sentry, true): sunflower(p)
        case (.launcher, true): peaPod(p)
        case (.lancer, true): cornCannon(p)
        case (.frost, true): stickyCap(p)
        case (.cache, true): basket(p)
        }
    }

    // MARK: Raw

    static func sprout(_ p: Pen) {
        p.shade(Pen.ellipse(50, 74, 26, 11), RGB(0x8A5A34), gloss: false)
        p.limb([(50, 72), (52, 58), (50, 46)], leafGreen.darker(0.1), width: 4)
        p.shade(Pen.leaf(50, 50, 26, 36, width: 9), leafGreen)
        p.shade(Pen.leaf(50, 46, 76, 28, width: 10), leafGreen.lighter(0.1))
    }

    static func beans(_ p: Pen) {
        let c = RGB(0xA8443F)
        let b1 = Pen.rotated(Pen.ellipse(60, 60, 19, 12), by: 0.45, around: (60, 60))
        let b2 = Pen.rotated(Pen.ellipse(40, 44, 20, 13), by: -0.35, around: (40, 44))
        p.groundShadow(50, 76, 28)
        p.shade(b1, c.darker(0.08))
        p.shade(b2, c)
        p.fill(Pen.rotated(Pen.ellipse(40, 49, 6, 2.5), by: -0.35, around: (40, 49)), RGB(0xF3D9C4))
        p.fill(Pen.rotated(Pen.ellipse(60, 65, 5.5, 2.3), by: 0.45, around: (60, 65)), RGB(0xF3D9C4))
    }

    static func carrot(_ p: Pen) {
        p.shade(Pen.leaf(50, 34, 34, 10, width: 5), leafGreen)
        p.shade(Pen.leaf(50, 34, 52, 6, width: 5), leafGreen.lighter(0.1))
        p.shade(Pen.leaf(50, 34, 68, 12, width: 5), leafGreen)
        let body = Pen.blob([(34, 34), (66, 34), (60, 60), (51, 90), (49, 90), (40, 60)])
        p.shade(body, RGB(0xF58A2C))
        for y in [46.0, 58.0, 70.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 42 + (y - 46) * 0.15, y: y))
            m.addLine(to: CGPoint(x: 50, y: y + 2))
            p.stroke(m, RGB(0xB85A1A), width: 2.5)
        }
    }

    static func dew(_ p: Pen) {
        let drop = CGMutablePath()
        drop.move(to: CGPoint(x: 50, y: 12))
        drop.addCurve(to: CGPoint(x: 74, y: 62), control1: CGPoint(x: 56, y: 28), control2: CGPoint(x: 74, y: 42))
        drop.addArc(center: CGPoint(x: 50, y: 62), radius: 24, startAngle: 0, endAngle: .pi, clockwise: false)
        drop.addCurve(to: CGPoint(x: 50, y: 12), control1: CGPoint(x: 26, y: 42), control2: CGPoint(x: 44, y: 28))
        drop.closeSubpath()
        p.groundShadow(50, 88, 20)
        p.shade(drop, RGB(0x5CC8F2))
        p.fill(Pen.leaf(38, 52, 42, 72, width: 3), RGB.white.alpha(0.7))
    }

    static func berry(_ p: Pen) {
        p.groundShadow(50, 86, 22)
        let body = Pen.blob([(26, 40), (50, 32), (74, 40), (72, 60), (54, 88), (46, 88), (28, 60)])
        p.shade(body, RGB(0xE8414E))
        p.dots([(40, 48), (56, 46), (64, 58), (48, 60), (36, 62), (56, 72), (46, 76)], r: 2.2, RGB(0xFFE07A))
        p.shade(Pen.star(50, 34, points: 5, outer: 15, inner: 6), leafGreen, gloss: false)
        p.limb([(50, 30), (50, 18)], leafGreen.darker(0.2), width: 3)
    }

    // MARK: Built

    static func sunflower(_ p: Pen) {
        p.limb([(50, 60), (48, 80), (50, 96)], leafGreen.darker(0.1), width: 6)
        p.shade(Pen.leaf(49, 84, 26, 76, width: 7), leafGreen)
        p.shade(Pen.leaf(51, 80, 74, 70, width: 7), leafGreen.lighter(0.1))
        for i in 0..<12 {
            let a = CGFloat(i) * .pi / 6
            p.shade(Pen.leaf(50 + cos(a) * 10, 44 + sin(a) * 10, 50 + cos(a) * 38, 44 + sin(a) * 38, width: 7.5), RGB(0xFFC63A), gloss: false, lineWidth: 3.5)
        }
        p.shade(Pen.circle(50, 44, 16), RGB(0x7A4A23))
        p.dots([(44, 40), (50, 37), (56, 40), (44, 48), (50, 45), (56, 48), (50, 52)], r: 2, RGB(0x4A2A12))
        // Face so the defenders feel alive.
        p.eye(44, 43, 3.6)
        p.eye(56, 43, 3.6)
    }

    static func peaPod(_ p: Pen) {
        p.groundShadow(50, 78, 38)
        let pod = Pen.blob([(6, 52), (26, 34), (74, 34), (94, 52), (74, 70), (26, 70)])
        p.shade(pod, RGB(0x6DBF45))
        p.fill(Pen.ellipse(50, 52, 34, 10), RGB(0x3E8A2C))
        for x in [30.0, 50.0, 70.0] as [CGFloat] {
            p.shade(Pen.circle(x, 52, 9), RGB(0xA5E66A), lineWidth: 3)
        }
        // Peas fly out both ends: it shoots along its row.
        p.shade(Pen.circle(4, 52, 5), RGB(0xA5E66A), gloss: false, lineWidth: 2.5)
        p.shade(Pen.circle(96, 52, 5), RGB(0xA5E66A), gloss: false, lineWidth: 2.5)
        p.limb([(50, 34), (46, 22), (56, 16)], leafGreen.darker(0.1), width: 3.5)
        p.shade(Pen.leaf(52, 22, 70, 14, width: 6), leafGreen)
    }

    static func cornCannon(_ p: Pen) {
        p.groundShadow(50, 90, 26)
        let cob = Pen.blob([(50, 4), (64, 18), (66, 56), (58, 80), (42, 80), (34, 56), (36, 18)])
        p.shade(cob, RGB(0xF7D046))
        for row in 0..<6 {
            let y = CGFloat(20 + row * 9)
            for col in -1...1 {
                p.fill(Pen.ellipse(50 + CGFloat(col) * 8, y, 3.6, 3.4), RGB(0xFFE88A))
            }
        }
        p.stroke(cob, width: 4.5)
        p.shade(Pen.leaf(50, 92, 22, 42, width: 11), leafGreen)
        p.shade(Pen.leaf(50, 92, 78, 42, width: 11), leafGreen.lighter(0.08))
    }

    static func stickyCap(_ p: Pen) {
        let goo = Pen.blob([(14, 84), (30, 76), (50, 78), (72, 74), (88, 84), (70, 94), (30, 94)])
        p.shade(goo, RGB(0x9BE3B8), gloss: false)
        p.shade(Pen.rect(38, 50, 24, 34, r: 8), RGB(0xF4E6C6))
        let cap = Pen.blob([(10, 58), (14, 34), (50, 12), (86, 34), (90, 58), (50, 62)])
        p.shade(cap, RGB(0xE2473B))
        p.dots([(30, 38), (52, 26), (70, 40), (44, 46)], r: 5.5, RGB(0xFFF4E0))
        p.fill(Pen.ellipse(40, 60, 3, 6), RGB(0x9BE3B8))
        p.fill(Pen.ellipse(62, 61, 2.5, 5), RGB(0x9BE3B8))
    }

    static func basket(_ p: Pen) {
        let handle = CGMutablePath()
        handle.addArc(center: CGPoint(x: 50, y: 50), radius: 30, startAngle: .pi, endAngle: 0, clockwise: false)
        p.stroke(handle, .ink, width: 11)
        p.stroke(handle, RGB(0xC98B4A), width: 5)
        for (x, y) in [(36.0, 46.0), (52.0, 42.0), (66.0, 47.0)] as [(CGFloat, CGFloat)] {
            p.shade(Pen.circle(x, y, 9), RGB(0xE8414E), lineWidth: 3.5)
        }
        p.shade(Pen.leaf(58, 40, 74, 30, width: 5), leafGreen)
        let body = Pen.poly([(14, 50), (86, 50), (76, 90), (24, 90)])
        p.shade(body, RGB(0xD09254))
        for y in [62.0, 74.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 18 + (y - 50) * 0.25, y: y)); m.addLine(to: CGPoint(x: 82 - (y - 50) * 0.25, y: y))
            p.stroke(m, RGB(0x8E5A2B), width: 2.5)
        }
        p.stroke(body)
        p.shade(Pen.star(80, 22, points: 4, outer: 9, inner: 3.5, rotation: 0), RGB(0xFFF3B0), gloss: false, lineWidth: 2.5)
    }

    // MARK: Enemies (facing up: they walk toward the top of the screen)

    static func enemy(_ t: EnemyType, _ p: Pen) {
        switch t {
        case .grunt: caterpillar(p)
        case .runner: cricket(p)
        case .brute: beetle(p)
        case .boss: spider(p)
        }
    }

    static func caterpillar(_ p: Pen) {
        let body = RGB(0x8DD14A)
        for (y, r) in [(84.0, 11.0), (68.0, 13.0), (51.0, 14.0)] as [(CGFloat, CGFloat)] {
            p.fill(Pen.ellipse(50 - r - 1, y + 4, 3, 2.5), .ink)
            p.fill(Pen.ellipse(50 + r + 1, y + 4, 3, 2.5), .ink)
            p.shade(Pen.circle(50, y, r), body)
            p.fill(Pen.circle(50 + r * 0.35, y + r * 0.2, r * 0.22), RGB(0xF6E65A))
        }
        p.limb([(44, 22), (38, 10), (34, 6)], .ink, width: 1.5)
        p.limb([(56, 22), (62, 10), (66, 6)], .ink, width: 1.5)
        p.fill(Pen.circle(34, 6, 3.5), RGB(0xF6E65A))
        p.fill(Pen.circle(66, 6, 3.5), RGB(0xF6E65A))
        p.shade(Pen.circle(50, 31, 15), RGB(0xB7E35C))
        p.eye(44, 29, 5)
        p.eye(56, 29, 5)
    }

    static func cricket(_ p: Pen) {
        let c = RGB(0xC2D447)
        // Big folded jumping legs.
        p.shade(Pen.leaf(38, 58, 20, 88, width: 7), c.darker(0.15))
        p.shade(Pen.leaf(62, 58, 80, 88, width: 7), c.darker(0.15))
        p.limb([(40, 46), (24, 38), (20, 28)], c.darker(0.3), width: 3.5)
        p.limb([(60, 46), (76, 38), (80, 28)], c.darker(0.3), width: 3.5)
        p.limb([(46, 22), (36, 8), (24, 4)], .ink, width: 1.5)
        p.limb([(54, 22), (64, 8), (76, 4)], .ink, width: 1.5)
        p.shade(Pen.ellipse(50, 58, 16, 28), c)
        p.shade(Pen.leaf(50, 44, 50, 88, width: 10), RGB(0x8DB33A), gloss: false)
        p.shade(Pen.circle(50, 30, 13), c.lighter(0.1))
        p.eye(44, 28, 5)
        p.eye(56, 28, 5)
        // Speed lines: this one is fast.
        for x in [30.0, 70.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: x, y: 92)); m.addLine(to: CGPoint(x: x, y: 99))
            p.stroke(m, RGB.white.alpha(0.8), width: 3)
        }
    }

    static func beetle(_ p: Pen) {
        let shell = RGB(0x2F9A86)
        for i in 0..<3 {
            let y = CGFloat(44 + i * 14)
            p.limb([(36, y), (18, y - 4), (12, y + 6)], .ink, width: 3, curved: false)
            p.limb([(64, y), (82, y - 4), (88, y + 6)], .ink, width: 3, curved: false)
        }
        p.shade(Pen.circle(50, 26, 13), RGB(0x2C3A4C))
        p.eye(44, 24, 4.2, angry: true)
        p.eye(56, 24, 4.2, angry: true)
        let body = Pen.ellipse(50, 60, 30, 32)
        p.shade(body, shell)
        let seam = CGMutablePath()
        seam.move(to: CGPoint(x: 50, y: 30)); seam.addLine(to: CGPoint(x: 50, y: 92))
        p.stroke(seam, width: 3.5)
        // Armour plates.
        p.fill(Pen.ellipse(38, 50, 6, 9), RGB.white.alpha(0.25))
        p.dots([(36, 72), (64, 72), (64, 50)], r: 3, shell.darker(0.35))
    }

    static func spider(_ p: Pen) {
        let body = RGB(0x3D2C5A)
        for side in [-1.0, 1.0] as [CGFloat] {
            for i in 0..<4 {
                let y = CGFloat(30 + i * 10)
                let reach = CGFloat(i < 2 ? -14 : 16)
                p.limb([(50 + side * 12, y + 8), (50 + side * 30, y - 6), (50 + side * 40, y + reach * 0.6 + 8)], body.lighter(0.15), width: 4)
            }
        }
        p.shade(Pen.ellipse(50, 66, 26, 28), body)
        p.fill(Pen.poly([(44, 58), (56, 58), (50, 68)]), RGB(0xE8414E))
        p.fill(Pen.poly([(44, 78), (56, 78), (50, 68)]), RGB(0xE8414E))
        p.shade(Pen.circle(50, 32, 16), body.lighter(0.12))
        for (x, y, r) in [(43.0, 28.0, 4.2), (57.0, 28.0, 4.2), (39.0, 36.0, 2.6), (61.0, 36.0, 2.6)] as [(CGFloat, CGFloat, CGFloat)] {
            p.fill(Pen.circle(x, y, r), RGB(0xFF4A4A))
            p.fill(Pen.circle(x - r * 0.3, y - r * 0.3, r * 0.35), .white)
        }
        p.shade(Pen.leaf(44, 44, 40, 54, width: 3), .white, gloss: false, lineWidth: 2)
        p.shade(Pen.leaf(56, 44, 60, 54, width: 3), .white, gloss: false, lineWidth: 2)
    }

    // MARK: Ground

    static func ground(alt: Bool, _ p: Pen) {
        // Tilled garden soil with furrows and pebbles.
        let soil = alt ? RGB(0x9A6A44) : RGB(0xA4744C)
        p.fill(Pen.rect(0, 0, 100, 100), soil)
        for y in [22.0, 50.0, 78.0] as [CGFloat] {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: 6, y: y)); m.addQuadCurve(to: CGPoint(x: 94, y: y), control: CGPoint(x: 50, y: y + 5))
            p.stroke(m, soil.darker(0.18), width: 3)
        }
        let pebbles: [(CGFloat, CGFloat)] = alt ? [(24, 36), (72, 64)] : [(68, 34), (30, 66)]
        p.dots(pebbles, r: 2.6, soil.lighter(0.25))
    }

    // MARK: Base (700×100 design space: one unit = 1/100 of a cell)

    static func base(_ p: Pen) {
        p.shade(Pen.rect(4, 8, 692, 90, r: 14), RGB(0xE3F4E6), gloss: false, lineWidth: 5)
        // Glass panes with frames.
        for i in 0..<14 {
            let x = CGFloat(12 + i * 49)
            p.fill(Pen.rect(x, 16, 43, 74, r: 6), RGB(0xBFE7F2))
            p.fill(Pen.leaf(x + 6, 82, x + 26, 22, width: 4), RGB.white.alpha(0.55))
            p.stroke(Pen.rect(x, 16, 43, 74, r: 6), RGB(0x5E8C6A), width: 3)
        }
        // Plants peeking inside.
        for i in 0..<7 {
            let x = CGFloat(50 + i * 100)
            p.shade(Pen.rect(x - 12, 70, 24, 20, r: 4), RGB(0xC9774A), gloss: false, lineWidth: 3)
            p.shade(Pen.leaf(x, 70, x - 16, 48, width: 7), leafGreen, gloss: false, lineWidth: 3)
            p.shade(Pen.leaf(x, 70, x + 16, 44, width: 7), leafGreen.lighter(0.1), gloss: false, lineWidth: 3)
        }
    }
}

extension GardenArt {
    /// Greenhouse wall: cream planks under a green roof trim.
    static func wallPiece(_ k: WallKind, _ p: Pen) {
        let body = RGB(0xEAD7B2)
        p.fill(Pen.rect(0, 10, 100, 90), body)
        for x in [25.0, 50.0, 75.0] as [CGFloat] {
            let m = CGMutablePath(); m.move(to: CGPoint(x: x, y: 14)); m.addLine(to: CGPoint(x: x, y: 100))
            p.stroke(m, body.darker(0.12), width: 2)
        }
        p.fill(Pen.rect(0, 94, 100, 6), body.darker(0.25))
        switch k {
        case .wall:
            p.shade(Pen.rect(36, 62, 28, 24, r: 5), RGB(0xC9774A), gloss: false, lineWidth: 3.5)
            p.shade(Pen.leaf(50, 62, 34, 40, width: 7), leafGreen, gloss: false, lineWidth: 3)
            p.shade(Pen.leaf(50, 62, 66, 36, width: 7), leafGreen.lighter(0.1), gloss: false, lineWidth: 3)
            p.shade(Pen.circle(50, 38, 7), RGB(0xF28AB0), gloss: false, lineWidth: 3)
        case .window:
            let hole = Pen.rect(20, 22, 60, 64, r: 8)
            p.punch(hole)
            p.fill(hole, RGB(0xBFE7F2, 0.28))
            p.fill(Pen.leaf(28, 76, 42, 30, width: 3), RGB.white.alpha(0.45))
            let bar = CGMutablePath(); bar.move(to: CGPoint(x: 50, y: 22)); bar.addLine(to: CGPoint(x: 50, y: 86))
            p.stroke(bar, RGB(0x5E8C6A), width: 3.5)
            p.stroke(hole, RGB(0x5E8C6A), width: 6)
        case .door:
            let hole = Pen.rect(20, 20, 60, 74, r: 10)
            p.punch(hole)
            p.fill(Pen.rect(20, 20, 60, 10, r: 4), RGB(0x2A2140, 0.25))
            // Doors swung open to the sides.
            p.shade(Pen.poly([(4, 24), (20, 20), (20, 94), (4, 90)]), RGB(0xA86B3C), gloss: false, lineWidth: 3)
            p.shade(Pen.poly([(96, 24), (80, 20), (80, 94), (96, 90)]), RGB(0xA86B3C), gloss: false, lineWidth: 3)
            p.stroke(hole, RGB(0x7A4A23), width: 6)
        }
        // Roof trim drawn last so it caps every column.
        p.shade(Pen.rect(-2, 0, 104, 16, r: 4), RGB(0x5E8C6A), gloss: false, lineWidth: 3.5)
        p.dots([(12, 8), (37, 8), (62, 8), (87, 8)], r: 2.5, RGB(0x86B98F))
    }

    /// Granny Fern, the head gardener.
    static func guide(talking: Bool, _ p: Pen) {
        let skin = RGB(0xF4C9A2)
        p.shade(Pen.blob([(14, 100), (20, 78), (50, 70), (80, 78), (86, 100)]), RGB(0x6DBF45))
        p.shade(Pen.rect(38, 70, 24, 30, r: 6), RGB(0xF7EBD3), gloss: false)
        p.shade(Pen.circle(50, 50, 24), skin)
        p.shade(Pen.circle(26, 50, 6), skin, gloss: false)
        p.shade(Pen.circle(74, 50, 6), skin, gloss: false)
        p.shade(Pen.blob([(28, 42), (34, 26), (50, 22), (66, 26), (72, 42), (60, 36), (40, 36)]), RGB(0xF2F2F2))
        // Straw hat with a flower.
        p.shade(Pen.ellipse(50, 26, 40, 9), RGB(0xE8C26A))
        p.shade(Pen.blob([(32, 26), (34, 8), (50, 4), (66, 8), (68, 26)]), RGB(0xF0CF7A))
        p.fill(Pen.rect(33, 18, 34, 6), RGB(0xE2473B))
        p.shade(Pen.star(66, 16, points: 5, outer: 8, inner: 4), RGB(0xFFF1F5), gloss: false, lineWidth: 2.5)
        p.fill(Pen.circle(66, 16, 2.5), RGB(0xFFC63A))
        // Glasses and face.
        p.stroke(Pen.circle(41, 50, 7), width: 2.5)
        p.stroke(Pen.circle(59, 50, 7), width: 2.5)
        p.dots([(41, 50), (59, 50)], r: 2.6, .ink)
        p.fill(Pen.ellipse(34, 60, 5, 3), RGB(0xF28A8A, 0.6))
        p.fill(Pen.ellipse(66, 60, 5, 3), RGB(0xF28A8A, 0.6))
        p.mouth(50, 62, width: 12, open: talking)
    }
}
