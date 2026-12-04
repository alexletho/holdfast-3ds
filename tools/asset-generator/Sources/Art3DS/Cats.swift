// The cats, drawn from scratch for the 3DS and split into parts for the puppet system (see Rig.swift). Every family
// is the same big-headed cat (one body, head, eyes, ears, tail and paws) on its family-coloured card; a family
// brings its fur and markings, its prop and its level II-IV accessories: II a scarf, III headgear, IV gold trim,
// a gold prop and a glow. Design space: 100 units per board cell.
import CoreGraphics
import Foundation
import HoldfastCore
import HoldfastArt

/// Draws with the context moved by (dx, dy) design units.
func shifted(_ p: Pen, _ dx: CGFloat, _ dy: CGFloat, _ body: () -> Void) {
    p.ctx.saveGState(); p.ctx.translateBy(x: dx, y: dy); body(); p.ctx.restoreGState()
}

/// Draws with the context turned by `angle` (radians, clockwise on screen) around (cx, cy).
func turned(_ p: Pen, _ angle: CGFloat, around c: (CGFloat, CGFloat), _ body: () -> Void) {
    p.ctx.saveGState(); p.ctx.translateBy(x: c.0, y: c.1); p.ctx.rotate(by: angle); p.ctx.translateBy(x: -c.0, y: -c.1)
    body(); p.ctx.restoreGState()
}

/// Where (x, y) lands when turned by `angle` around c.
func turnedPoint(_ x: CGFloat, _ y: CGFloat, _ angle: CGFloat, around c: (CGFloat, CGFloat)) -> (CGFloat, CGFloat) {
    let dx = x - c.0, dy = y - c.1
    return (c.0 + dx * cos(angle) - dy * sin(angle), c.1 + dx * sin(angle) + dy * cos(angle))
}

func radialGlow(_ p: Pen, _ x: CGFloat, _ y: CGFloat, _ r: CGFloat, _ c: RGB, _ a: CGFloat) {
    let g = CGGradient(colorsSpace: CGColorSpace(name: CGColorSpace.sRGB), colors: [c.alpha(a).cgColor, c.alpha(0).cgColor] as CFArray, locations: [0, 1])!
    p.ctx.drawRadialGradient(g, startCenter: CGPoint(x: x, y: y), startRadius: 0, endCenter: CGPoint(x: x, y: y), endRadius: r, options: [])
}

private func line(_ p: Pen, _ x0: CGFloat, _ y0: CGFloat, _ x1: CGFloat, _ y1: CGFloat, _ c: RGB, _ w: CGFloat) {
    let m = CGMutablePath(); m.move(to: CGPoint(x: x0, y: y0)); m.addLine(to: CGPoint(x: x1, y: y1))
    p.stroke(m, c, width: w)
}

private let cream = RGB(0xFFF1DA), pink = RGB(0xF58BA0), gold = RGB(0xFFD54F)

// MARK: - The shared cat

/// The cat sits 5 units higher than its drawing coordinates, so its paws clear the level stars.
private let catDY: CGFloat = -5

private func catPart(_ name: String, _ role: String, _ parent: String?, _ pivot: (CGFloat, CGFloat), _ draw: @escaping (Pen) -> Void) -> PartSpec {
    PartSpec(name: name, role: role, parent: parent, pivot: (pivot.0, pivot.1 + catDY)) { p in shifted(p, 0, catDY) { draw(p) } }
}

private func card(_ kind: Kind, _ tier: Int, _ p: Pen) {
    let fam = ArtPalette.family(kind)
    let fill: [CGFloat] = [0, 0.72, 0.5, 0.28, 0.1]
    p.shade(Pen.rect(4, 4, 92, 92, r: 16), fam.lighter(fill[tier]), gloss: tier >= 3, lineWidth: 5)
    let edge = tier == 1 ? fam.lighter(0.35) : tier == 2 ? fam : fam.darker(0.25)
    p.stroke(Pen.rect(9, 9, 82, 82, r: 12), edge, width: tier >= 3 ? 7 : 5)
    if tier >= 4 { p.stroke(Pen.rect(13, 13, 74, 74, r: 9), gold, width: 3) }   // gold inner trim
    p.ctx.saveGState(); p.ctx.translateBy(x: 68, y: 4); p.ctx.scaleBy(x: 0.28, y: 0.28)
    CatArt.badge(kind, p)
    p.ctx.restoreGState()
    p.fill(Pen.ellipse(50, 84, 25, 5.5), RGB.ink.alpha(0.2))   // the cat's shadow
}

private func star(_ tier: Int, _ i: Int, _ p: Pen) {
    let x = 50 + CGFloat(i) * 15 - CGFloat(tier - 1) * 7.5
    p.shade(Pen.star(x, 91, points: 4, outer: 8.5, inner: 3.6, rotation: 0), ArtPalette.tier(tier).lighter(0.25), gloss: false, lineWidth: 2.2)
}

/// One arm: it hangs from its shoulder (the first point, its pivot) to the paw.
private struct Arm { let pts: [(CGFloat, CGFloat)]; let paw: (CGFloat, CGFloat) }

/// What one family brings to the shared cat.
private struct CatFamily {
    let name: String                     // rig names are "<name><tier>"
    let kind: Kind
    let fur, stripe: RGB
    let tail: (pivot: (CGFloat, CGFloat), draw: (Pen) -> Void)
    let bodyMarks: (Pen) -> Void         // over the body and its pale belly
    let headMarks: (Pen) -> Void         // over the head, under the blush and muzzle
    let arms: (left: Arm, right: Arm)
    let held: (Int) -> [PartSpec]        // by tier: in front of the body, behind the paws (a prop held in them)
    let front: (Int) -> [PartSpec]       // by tier: last, in front of everything (scarf, headgear, effects)
}

private func catRig(_ f: CatFamily, _ tier: Int) -> RigSpec {
    var parts: [PartSpec] = []
    if tier >= 4 {
        parts.append(PartSpec(name: "glow", role: "GLOW", parent: nil, pivot: (50, 50)) { p in radialGlow(p, 50, 50, 66, gold, 0.75) })
    }
    parts.append(PartSpec(name: "card", role: "CARD", parent: nil, pivot: (50, 96)) { p in card(f.kind, tier, p) })
    for i in 0..<tier {
        parts.append(PartSpec(name: "star\(i + 1)", role: "STAR\(i + 1)", parent: "card", pivot: (50 + CGFloat(i) * 15 - CGFloat(tier - 1) * 7.5, 91)) { p in star(tier, i, p) })
    }
    parts.append(catPart("tail", "TAIL", "body", f.tail.pivot, f.tail.draw))
    parts.append(catPart("body", "BODY", nil, (50, 88)) { p in
        p.shade(Pen.blob([(30, 90), (27, 74), (35, 61), (50, 57), (65, 61), (73, 74), (70, 90)]), f.fur)
        p.fill(Pen.ellipse(50, 78, 11, 9.5), cream)
        f.bodyMarks(p)
    })
    parts += f.held(tier)
    for (side, arm) in [("l", f.arms.left), ("r", f.arms.right)] {
        parts.append(catPart("arm_\(side)", side == "l" ? "PAW_L" : "PAW_R", "body", arm.pts[0]) { p in
            p.limb(arm.pts, f.fur, width: 8)
            p.shade(Pen.ellipse(arm.paw.0, arm.paw.1, 6.2, 4.6), cream, gloss: false, lineWidth: 3)
        })
    }
    for (side, pts, inner, pivot) in [("l", [(27.0, 40.0), (29.0, 17.0), (45.0, 27.0)], [(31.0, 35.0), (32.0, 23.0), (40.5, 28.5)], (36.0, 33.0)),
                                      ("r", [(73.0, 40.0), (71.0, 17.0), (55.0, 27.0)], [(69.0, 35.0), (68.0, 23.0), (59.5, 28.5)], (64.0, 33.0))]
        as [(String, [(CGFloat, CGFloat)], [(CGFloat, CGFloat)], (CGFloat, CGFloat))] {
        parts.append(catPart("ear_\(side)", side == "l" ? "EAR_L" : "EAR_R", "head", pivot) { p in
            p.shade(Pen.blob(pts), f.fur, gloss: false)
            p.fill(Pen.poly(inner), pink)
        })
    }
    parts.append(catPart("head", "HEAD", "body", (50, 64)) { p in
        p.shade(Pen.blob([(50, 23), (67, 26), (76, 40), (75, 54), (65, 65), (50, 67), (35, 65), (25, 54), (24, 40), (33, 26)]), f.fur)
        f.headMarks(p)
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
    parts += f.front(tier)
    return RigSpec(name: "\(f.name)\(tier)", pxPerUnit: 0.64, parts: parts)
}

/// The cat of family `kind` at level `tier` (1...4).
func catRig(_ kind: Kind, _ tier: Int) -> RigSpec {
    precondition((1...4).contains(tier), "cat levels are 1...4")
    switch kind {
    case .sentry: return catRig(towerCat, tier)
    case .launcher: return catRig(gunCat, tier)
    case .lancer: return catRig(archerCat, tier)
    default: fatalError("no cat drawn yet for \(kind)")
    }
}

/// The families drawn so far.
let catKinds: [Kind] = [.sentry, .launcher, .lancer]

// MARK: - Tower Cat: an orange cat; a scarf, a castle-turret hat, a gold turret

private let towerFur = RGB(0xF7A048), towerDark = RGB(0xD06A26)

private func scarfColor(_ tier: Int) -> RGB { [RGB(0xE2453C), RGB(0xE2453C), RGB(0xE2453C), RGB(0x3F7FE0), RGB(0x8E5BE8)][tier] }

private func turret(_ gold: Bool, _ p: Pen) {
    let stone = gold ? RGB(0xFFCB45) : RGB(0xB9B3CB)
    p.limb([(50, 16), (50, 4)], RGB(0x8A6A4A), width: 1.6, curved: false)                  // flag pole
    p.shade(Pen.poly([(51, 4), (62, 7.5), (51, 11)]), gold ? RGB(0x9B5CF0) : towerDark, gloss: false, lineWidth: 2.5)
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

private let towerCat = CatFamily(
    name: "tower", kind: .sentry, fur: towerFur, stripe: towerDark,
    tail: ((66, 84), { p in
        p.limb([(64, 84), (88, 86), (85, 64)], towerFur, width: 9)
        p.shade(Pen.circle(85, 63, 5.2), towerDark, gloss: false, lineWidth: 3)
    }),
    bodyMarks: { p in
        for (x0, y0, x1, y1) in [(30.5, 72, 36, 70.5), (30, 78, 35.5, 77), (69.5, 72, 64, 70.5), (70, 78, 64.5, 77)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            line(p, x0, y0, x1, y1, towerDark, 3)
        }
    },
    headMarks: { p in
        for (x0, y0, x1, y1) in [(50, 27, 50, 33.5), (44, 28.5, 45, 33.5), (56, 28.5, 55, 33.5)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            line(p, x0, y0, x1, y1, towerDark, 3)
        }
    },
    arms: (Arm(pts: [(39, 70), (37, 79), (39, 86)], paw: (39, 88)), Arm(pts: [(61, 70), (63, 79), (61, 86)], paw: (61, 88))),
    held: { _ in [] },
    front: { tier in
        var parts: [PartSpec] = []
        if tier >= 2 {   // in front of the chin
            parts.append(catPart("scarf", "SCARF", "body", (50, 67)) { p in
                let c = scarfColor(tier)
                p.shade(Pen.poly([(57, 69), (66, 80), (60, 82.5), (53, 71)]), c.darker(0.12), gloss: false, lineWidth: 3)
                p.shade(Pen.rect(33, 62.5, 34, 8.5, r: 4.25), c, lineWidth: 3.5)
                if tier >= 4 { p.dots([(40, 66.75), (50, 66.75), (60, 66.75)], r: 1.6, gold) }
            })
        }
        if tier >= 3 {
            parts.append(catPart("hat", "HAT", "head", (50, 33)) { p in shifted(p, 0, 2.5) { turret(tier >= 4, p) } })
        }
        return parts
    })

// MARK: - Gun Cat: a grey tabby in a green cap with a cork popgun; a cork bandolier, goggles, a gold popgun

private let gunFur = RGB(0xCFCAC4), gunStripe = RGB(0x6E6878)
private let capGreen = RGB(0x2F8F3F), cork = RGB(0xD9A35E), leather = RGB(0x8B5A3C), brass = RGB(0xC8963E)

/// The popgun rests tilted up a little, turning around its grip (under the right paw).
private let grip: (CGFloat, CGFloat) = (53, 78), gunTilt: CGFloat = -0.14

/// A toy popgun held across the body: a wooden stock, a fat red barrel, a flared muzzle with a cork in it.
/// Bold and simple, so its shape reads at game size.
private func popgun(_ golden: Bool, _ p: Pen) {
    let wood = golden ? RGB(0xE0A033) : RGB(0xB7793F), barrel = golden ? RGB(0xFFCB45) : RGB(0xEA4E3A)
    let flare = golden ? RGB(0xB86BFF) : brass
    turned(p, gunTilt, around: grip) {
        p.shade(Pen.blob([(22, 73), (36, 72.5), (46, 74), (48, 79), (44, 85.5), (32, 87.5), (22.5, 86.5), (19.5, 80)]), wood, gloss: false, lineWidth: 3.5)
        line(p, 25, 79.5, 40, 78.5, wood.darker(0.25), 1.8)   // wood grain
        p.shade(Pen.rect(41, 72, 38, 12, r: 4), barrel, lineWidth: 3.5)
        p.shade(Pen.poly([(76, 72.5), (86, 68.5), (86, 87.5), (76, 83.5)]), flare, gloss: false, lineWidth: 3)   // the flared muzzle
        p.shade(Pen.rect(85, 72.5, 6.5, 11, r: 2.5), cork, gloss: false, lineWidth: 2.5)                          // the cork
        p.dots([(87.6, 75.8), (89.2, 79.8)], r: 0.9, cork.darker(0.35))
    }
}

/// The cork-pop star at the muzzle, shown for a few frames when the Gun Cat fires.
private let muzzleAt = turnedPoint(98, 78, gunTilt, around: grip)
private func corkPop(_ p: Pen) {
    let (x, y) = muzzleAt
    p.shade(Pen.star(x, y, points: 8, outer: 12, inner: 5.5, rotation: 0.2), RGB(0xFFE66B), gloss: false, lineWidth: 2.5)
    p.fill(Pen.circle(x, y, 4), .white)
}

/// The green cap: II-IV keep it; III adds goggles on it; IV gives the goggles and the button gold.
private func cap(_ tier: Int, _ p: Pen) {
    p.shade(Pen.blob([(31, 32), (32, 21), (40, 14.5), (50, 12.5), (60, 14.5), (68, 21), (69, 32), (50, 33)]), capGreen, lineWidth: 3.5)
    line(p, 50, 14, 50, 31, capGreen.darker(0.3), 1.6)                                                 // the seam
    p.shade(Pen.circle(50, 13.2, 2.6), tier >= 4 ? gold : capGreen.darker(0.2), gloss: false, lineWidth: 2)
    p.shade(Pen.blob([(29, 33.5), (50, 30), (75, 31.5), (77, 35), (52, 37.5), (30, 36.5)]), capGreen.darker(0.22), gloss: false, lineWidth: 3)   // the peak
    if tier >= 3 {
        let rim = tier >= 4 ? gold : brass
        let strap = CGMutablePath(); strap.move(to: CGPoint(x: 32, y: 24)); strap.addQuadCurve(to: CGPoint(x: 68, y: 24), control: CGPoint(x: 50, y: 20))
        p.stroke(strap, .ink, width: 5.5)
        p.stroke(strap, RGB(0x5A4636), width: 3)
        for x in [42.5, 57.5] as [CGFloat] {
            p.shade(Pen.circle(x, 22.5, 6), rim, gloss: false, lineWidth: 2.5)
            p.shade(Pen.circle(x, 22.5, 3.6), RGB(0x8FDDF2), outline: false, gloss: false)
            p.fill(Pen.circle(x - 1.3, 21.2, 1.2), .white)
        }
    }
}

/// The cork bandolier worn as a scarf: a leather band with corks in its loops (gold-capped at IV).
private func bandolier(_ tier: Int, _ p: Pen) {
    p.shade(Pen.rect(33, 62.5, 34, 8.5, r: 4.25), leather, lineWidth: 3.5)
    for x in [39.0, 46.0, 54.0, 61.0] as [CGFloat] {
        p.shade(Pen.rect(x - 2.3, 61, 4.6, 11.5, r: 1.8), cork, gloss: false, lineWidth: 1.8)
        if tier >= 4 { p.fill(Pen.rect(x - 1.4, 61.8, 2.8, 2.4, r: 1), gold) }
    }
}

private let gunCat = CatFamily(
    name: "gun", kind: .launcher, fur: gunFur, stripe: gunStripe,
    // A ringed tail, curling up on the left (the popgun reaches out to the right).
    tail: ((34, 84), { p in
        let m = CGMutablePath(); m.move(to: CGPoint(x: 36, y: 84)); m.addQuadCurve(to: CGPoint(x: 15, y: 64), control: CGPoint(x: 12, y: 86))
        p.limb([(36, 84), (12, 86), (15, 64)], gunFur, width: 9)
        p.ctx.saveGState(); p.ctx.setLineDash(phase: 2, lengths: [2.8, 5.6]); p.ctx.setLineCap(.butt)
        p.ctx.setStrokeColor(gunStripe.cgColor); p.ctx.setLineWidth(9); p.ctx.addPath(m); p.ctx.strokePath(); p.ctx.restoreGState()
        p.shade(Pen.circle(15, 63, 5.2), gunStripe, gloss: false, lineWidth: 3)
    }),
    bodyMarks: { p in
        for (x0, y0, x1, y1) in [(29.5, 69, 35, 68), (28.5, 74.5, 34.5, 74), (28.5, 80, 34, 80),
                                 (70.5, 69, 65, 68), (71.5, 74.5, 65.5, 74), (71.5, 80, 66, 80)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            line(p, x0, y0, x1, y1, gunStripe, 2.4)
        }
    },
    headMarks: { p in   // tabby cheek stripes (the cap covers the forehead)
        for (x0, y0, x1, y1) in [(24.5, 43.5, 31, 44.5), (25, 48.5, 31.5, 48.5), (75.5, 43.5, 69, 44.5), (75, 48.5, 68.5, 48.5)] as [(CGFloat, CGFloat, CGFloat, CGFloat)] {
            line(p, x0, y0, x1, y1, gunStripe, 2.4)
        }
        line(p, 50, 35, 50, 39, gunStripe, 2.4)
    },
    // Both paws on the popgun: the left on the stock, the right on the grip.
    arms: (Arm(pts: [(39, 70), (33, 75), (37, 79)], paw: (37, 79.5)), Arm(pts: [(61, 70), (61, 76), (54, 78)], paw: (53, 78.5))),
    held: { tier in
        [catPart("gun", "GUN", "body", grip) { p in popgun(tier >= 4, p) }]
    },
    front: { tier in
        var parts: [PartSpec] = []
        if tier >= 2 { parts.append(catPart("scarf", "SCARF", "body", (50, 67)) { p in bandolier(tier, p) }) }
        parts.append(catPart("hat", "HAT", "head", (50, 33)) { p in cap(tier, p) })
        parts.append(catPart("muzzle", "MUZZLE", "gun", muzzleAt) { p in corkPop(p) })
        return parts
    })

// MARK: - Archer Cat: a slate-grey cat with a white face and chest in a feathered purple cap, a short bow held upright;
// II a purple scarf, III a quiver over the shoulder, IV a gold bow, gold trim and glow

private let archerFur = RGB(0x8C93A8), archerDark = RGB(0x5D6479)
private let capPurple = RGB(0x7A4FD6), scarfPurple = RGB(0xA46BF2), bowWood = RGB(0x9B6A3C), quiverBrown = RGB(0x7A4B2E)

/// The bow stands at the body's left edge, held by the left paw at its grip (the part's pivot); the right paw rests on
/// the string. The string is two parts, split where the paw rests, each turning around its nock when the paw draws
/// (puppet.c's string_follows_paw uses these numbers: string x 40, nocks y 44 and 92, paw at (40, 77)).
private let bowGrip: (CGFloat, CGFloat) = (21, 68)
private let stringX: CGFloat = 40, stringTop: CGFloat = 44, stringMid: CGFloat = 77, stringBottom: CGFloat = 92

/// A short recurve bow, upright: thick wooden limbs bowing out to the left, a wrapped grip. Chunky, so it reads at
/// game size; IV is gold with a purple gem. It keeps clear of the card's edge.
private func bow(_ golden: Bool, _ p: Pen) {
    let wood = golden ? RGB(0xFFCB45) : bowWood
    let limbs: [(CGFloat, CGFloat)] = [(41, 43), (29, 49), (22, 58), (20.5, 68), (22, 78), (29, 87), (41, 93)]
    p.limb(limbs, wood, width: 7)
    p.shade(Pen.rect(16.5, 61.5, 9, 13, r: 3), golden ? RGB(0xB86BFF) : capPurple, gloss: golden, lineWidth: 2.5)   // the grip wrap
    for (x, y) in [(41.0, 43.0), (41.0, 93.0)] as [(CGFloat, CGFloat)] { p.shade(Pen.circle(x, y, 3.4), golden ? gold : cream, gloss: false, lineWidth: 2) }   // the nocks
}

/// One half of the string, from `y0` to `y1`.
private func bowString(_ y0: CGFloat, _ y1: CGFloat, _ p: Pen) {
    line(p, stringX, y0, stringX, y1, RGB.ink, 4.6)
    line(p, stringX, y0, stringX, y1, cream, 2.4)
}

/// The quiver on the cat's back: it shows over the right shoulder with its arrows' feathers, held by a strap across the chest.
private func quiver(_ golden: Bool, _ p: Pen) {
    let trim = golden ? gold : quiverBrown.darker(0.25)
    for (x0, y0, x1, y1, c) in [(70.0, 58.0, 76.0, 46.0, cream), (74.0, 61.0, 83.0, 51.0, scarfPurple), (78.0, 65.0, 88.0, 57.0, cream)] as [(CGFloat, CGFloat, CGFloat, CGFloat, RGB)] {
        line(p, x0, y0, x1, y1, RGB.ink, 6)
        line(p, x0, y0, x1, y1, c, 3.4)
    }
    p.shade(Pen.blob([(64, 66), (74, 59), (86, 70), (90, 80), (80, 90), (68, 88), (62, 78)]), quiverBrown, lineWidth: 3.5)
    p.shade(Pen.rect(62, 76, 28, 4.5, r: 1.5), trim, gloss: false, lineWidth: 2)
    p.limb([(35, 60), (50, 74), (66, 84)], leather, width: 5, curved: false)                  // the strap across the chest
}

/// The cap: a soft purple crown with a curled tip, a pale band, and a long feather (IV: gold band and feather).
private func archerCap(_ tier: Int, _ p: Pen) {
    let gilt = tier >= 4
    p.shade(Pen.blob([(31, 33), (29, 20), (26, 10), (36, 14), (50, 12.5), (62, 15.5), (69, 23), (70, 34), (50, 35)]), capPurple, lineWidth: 3.5)
    p.shade(Pen.blob([(29, 33.5), (50, 31), (72, 32.5), (73, 36.5), (50, 38), (30, 37)]), gilt ? gold : capPurple.lighter(0.45), gloss: false, lineWidth: 3)
    let plume = gilt ? gold : RGB(0xF2547A)
    p.shade(Pen.blob([(38, 22), (34, 12), (24, 7), (14, 10), (11, 19), (15, 29), (22, 25), (30, 27)]), plume, gloss: false, lineWidth: 2.6)
    p.limb([(35, 23), (24, 16), (15, 14)], plume.darker(0.32), width: 1.8)
}

private func archerScarf(_ tier: Int, _ p: Pen) {
    p.shade(Pen.poly([(43, 69), (34, 80), (40, 82.5), (47, 71)]), scarfPurple.darker(0.12), gloss: false, lineWidth: 3)
    p.shade(Pen.rect(33, 62.5, 34, 8.5, r: 4.25), scarfPurple, lineWidth: 3.5)
    if tier >= 4 { p.dots([(40, 66.75), (50, 66.75), (60, 66.75)], r: 1.6, gold) }
}

private let archerCat = CatFamily(
    name: "archer", kind: .lancer, fur: archerFur, stripe: archerDark,
    // A plain tail curling up on the right (the bow is on the left).
    tail: ((66, 84), { p in
        p.limb([(64, 84), (88, 86), (85, 62)], archerFur, width: 10)
    }),
    bodyMarks: { p in   // a white chest bib over the pale belly
        p.fill(Pen.blob([(40, 62), (50, 60), (60, 62), (62, 76), (50, 86), (38, 76)]), .white)
    },
    headMarks: { p in   // a white mask: a blaze down the forehead widening over the cheeks and muzzle
        p.fill(Pen.blob([(50, 30), (56, 38), (64, 48), (73, 56), (63, 65), (50, 66.5), (37, 65), (27, 56), (36, 48), (44, 38)]), .white)
    },
    arms: (Arm(pts: [(39, 70), (32, 72), (24, 69.5)], paw: (23, 69)),
           // The string arm turns around its top end, hidden under the chin, so the paw swings back along the draw.
           Arm(pts: [(47, 64), (45, 71), (41, 77)], paw: (40, 77.5))),
    held: { tier in
        var parts: [PartSpec] = []
        if tier >= 3 { parts.append(catPart("quiver", "NONE", "body", (60, 70)) { p in quiver(tier >= 4, p) }) }
        parts.append(catPart("bow", "BOW", "body", bowGrip) { p in bow(tier >= 4, p) })
        parts.append(catPart("string_u", "STRING_U", "bow", (stringX, stringTop)) { p in bowString(stringTop, stringMid, p) })
        parts.append(catPart("string_l", "STRING_L", "bow", (stringX, stringBottom)) { p in bowString(stringMid, stringBottom, p) })
        return parts
    },
    front: { tier in
        var parts: [PartSpec] = []
        if tier >= 2 { parts.append(catPart("scarf", "SCARF", "body", (50, 67)) { p in archerScarf(tier, p) }) }
        parts.append(catPart("hat", "HAT", "head", (50, 33)) { p in archerCap(tier, p) })
        return parts
    })
