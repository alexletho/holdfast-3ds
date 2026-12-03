import CoreGraphics

public enum ArtTheme: String, CaseIterable, Sendable, Hashable {
    case garden, outpost, reef
}

/// Every drawable in the game. All drawings use a 100×100 design space, top-left origin.
public enum Sprite: Hashable, Sendable {
    case piece(ArtTheme, Kind, built: Bool)
    case enemy(ArtTheme, EnemyType)
    /// Platform under built pieces; colour shows the level.
    case pedestal(tier: Int)
    /// Small round icon that says what a family does (area / row / column / slow / moves).
    case badge(Kind)
    case ground(ArtTheme, alt: Bool)
    /// One column of the defended wall. Windows and doors have a see-through opening.
    case wall(ArtTheme, WallKind)
    /// The theme's talking guide; `talking` draws the mouth open.
    case guide(ArtTheme, talking: Bool)

    public func draw(in p: Pen) {
        switch self {
        case let .piece(theme, kind, built):
            switch theme {
            case .garden: GardenArt.piece(kind, built: built, p)
            case .outpost: OutpostArt.piece(kind, built: built, p)
            case .reef: ReefArt.piece(kind, built: built, p)
            }
        case let .enemy(theme, type):
            switch theme {
            case .garden: GardenArt.enemy(type, p)
            case .outpost: OutpostArt.enemy(type, p)
            case .reef: ReefArt.enemy(type, p)
            }
        case let .pedestal(tier): SharedArt.pedestal(tier: tier, p)
        case let .badge(kind): SharedArt.badge(kind, p)
        case let .wall(theme, kind):
            switch theme {
            case .garden: GardenArt.wallPiece(kind, p)
            case .outpost: OutpostArt.wallPiece(kind, p)
            case .reef: ReefArt.wallPiece(kind, p)
            }
        case let .guide(theme, talking):
            switch theme {
            case .garden: GardenArt.guide(talking: talking, p)
            case .outpost: OutpostArt.guide(talking: talking, p)
            case .reef: ReefArt.guide(talking: talking, p)
            }
        case let .ground(theme, alt):
            switch theme {
            case .garden: GardenArt.ground(alt: alt, p)
            case .outpost: OutpostArt.ground(alt: alt, p)
            case .reef: ReefArt.ground(alt: alt, p)
            }
        }
    }
}

/// Family colours, shared by art and UI so each family is recognisable in every theme.
public enum ArtPalette {
    public static func family(_ k: Kind) -> RGB {
        switch k {
        case .sentry: return RGB(0xF2804A)
        case .launcher: return RGB(0x64C25A)
        case .lancer: return RGB(0x8C78F0)
        case .frost: return RGB(0x4CC3F0)
        case .cache: return RGB(0xF7C531)
        }
    }
    public static func tier(_ t: Int) -> RGB {
        switch t {
        case 1: return RGB(0xB9A48C)
        case 2: return RGB(0x9FD3F5)
        case 3: return RGB(0xFFC83D)
        default: return RGB(0xC08BFF)   // level IV: crystal violet
        }
    }
}

enum SharedArt {
    static func pedestal(tier: Int, _ p: Pen) {
        let c = ArtPalette.tier(tier)
        if tier == 3 {
            p.fill(Pen.circle(50, 56, 47), RGB(0xFFE27A, 0.35))
        } else if tier >= 4 {
            p.fill(Pen.circle(50, 56, 48), RGB(0xD9B8FF, 0.45))
            p.shade(Pen.star(50, 56, points: 8, outer: 50, inner: 38), RGB(0xE9D8FF, 0.5), outline: false, gloss: false)
        }
        p.shade(Pen.ellipse(50, 80, 42, 15), c.darker(0.25), gloss: false)
        p.shade(Pen.ellipse(50, 75, 42, 15), c)
        // Level gems on the rim.
        for i in 0..<tier {
            let x = 50 + CGFloat(i - (tier - 1)) * 11 + CGFloat(tier - 1) * 5.5
            p.shade(Pen.star(x, 86, points: 4, outer: 6.5, inner: 3, rotation: 0), tier == 3 ? RGB(0xFFF3B0) : tier >= 4 ? RGB(0xF3E8FF) : .white, gloss: false, lineWidth: 2.2)
        }
    }

    static func badge(_ k: Kind, _ p: Pen) {
        let bg = ArtPalette.family(k)
        p.shade(Pen.circle(50, 50, 44), bg, gloss: false, lineWidth: 7)
        var pen = p
        pen.line = 9
        let w = RGB.white
        func arrow(_ x1: CGFloat, _ y1: CGFloat, _ x2: CGFloat, _ y2: CGFloat) {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: x1, y: y1)); m.addLine(to: CGPoint(x: x2, y: y2))
            pen.stroke(m, w, width: 9)
            let a = atan2(y2 - y1, x2 - x1)
            let head = Pen.poly([(x2 + cos(a) * 9, y2 + sin(a) * 9),
                                 (x2 + cos(a + 2.3) * 12, y2 + sin(a + 2.3) * 12),
                                 (x2 + cos(a - 2.3) * 12, y2 + sin(a - 2.3) * 12)])
            pen.fill(head, w)
        }
        switch k {
        case .sentry:
            pen.fill(Pen.circle(50, 50, 9), w)
            for i in 0..<8 {
                let a = CGFloat(i) * .pi / 4
                let r1: CGFloat = 17, r2: CGFloat = 26
                arrow(50 + cos(a) * r1, 50 + sin(a) * r1, 50 + cos(a) * r2, 50 + sin(a) * r2)
            }
        case .launcher:
            arrow(42, 50, 18, 50); arrow(58, 50, 82, 50)
            pen.fill(Pen.circle(50, 50, 7), w)
        case .lancer:
            arrow(50, 42, 50, 18); arrow(50, 58, 50, 82)
            pen.fill(Pen.circle(50, 50, 7), w)
        case .frost:
            for i in 0..<3 {
                let a = CGFloat(i) * .pi / 3 + .pi / 2
                let m = CGMutablePath()
                m.move(to: CGPoint(x: 50 + cos(a) * 28, y: 50 + sin(a) * 28))
                m.addLine(to: CGPoint(x: 50 - cos(a) * 28, y: 50 - sin(a) * 28))
                pen.stroke(m, w, width: 8)
            }
            pen.fill(Pen.circle(50, 50, 8), w)
        case .cache:
            pen.fill(Pen.rect(42, 22, 16, 56, r: 4), w)
            pen.fill(Pen.rect(22, 42, 56, 16, r: 4), w)
        }
    }
}
