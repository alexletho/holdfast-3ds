import CoreGraphics
import Foundation

/// sRGB colour helper for the drawing code.
public struct RGB: Sendable, Hashable {
    public var r, g, b, a: CGFloat
    public init(_ hex: UInt32, _ a: CGFloat = 1) {
        r = CGFloat((hex >> 16) & 0xFF) / 255
        g = CGFloat((hex >> 8) & 0xFF) / 255
        b = CGFloat(hex & 0xFF) / 255
        self.a = a
    }
    public init(r: CGFloat, g: CGFloat, b: CGFloat, a: CGFloat = 1) { self.r = r; self.g = g; self.b = b; self.a = a }

    public func mix(_ o: RGB, _ t: CGFloat) -> RGB { RGB(r: r + (o.r - r) * t, g: g + (o.g - g) * t, b: b + (o.b - b) * t, a: a + (o.a - a) * t) }
    public func lighter(_ t: CGFloat) -> RGB { mix(RGB(0xFFFFFF), t) }
    public func darker(_ t: CGFloat) -> RGB { mix(RGB(0x1B1530), t) }
    public func alpha(_ a: CGFloat) -> RGB { RGB(r: r, g: g, b: b, a: a) }
    var cg: CGColor { CGColor(srgbRed: r, green: g, blue: b, alpha: a) }

    /// The outline colour used everywhere: a deep inky purple.
    public static let ink = RGB(0x2A2140)
    public static let white = RGB(0xFFFFFF)
}

/// Drawing surface in a 100×100 design space with the origin at the top-left.
public struct Pen {
    public let ctx: CGContext
    public var line: CGFloat = 4.5

    public init(ctx: CGContext, line: CGFloat = 4.5) {
        self.ctx = ctx
        self.line = line
    }

    // MARK: Shapes

    public static func circle(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat) -> CGPath {
        CGPath(ellipseIn: CGRect(x: x - r, y: y - r, width: 2 * r, height: 2 * r), transform: nil)
    }
    public static func ellipse(_ x: CGFloat, _ y: CGFloat, _ rx: CGFloat, _ ry: CGFloat) -> CGPath {
        CGPath(ellipseIn: CGRect(x: x - rx, y: y - ry, width: 2 * rx, height: 2 * ry), transform: nil)
    }
    public static func rect(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, r: CGFloat = 0) -> CGPath {
        let rr = min(r, w / 2, h / 2)
        return CGPath(roundedRect: CGRect(x: x, y: y, width: w, height: h), cornerWidth: rr, cornerHeight: rr, transform: nil)
    }
    public static func poly(_ pts: [(CGFloat, CGFloat)]) -> CGPath {
        let p = CGMutablePath()
        p.addLines(between: pts.map { CGPoint(x: $0.0, y: $0.1) })
        p.closeSubpath()
        return p
    }
    /// Smooth closed blob through the points (Catmull-Rom style with quad curves through midpoints).
    public static func blob(_ pts: [(CGFloat, CGFloat)]) -> CGPath {
        let p = CGMutablePath()
        let n = pts.count
        func mid(_ i: Int) -> CGPoint {
            let a = pts[i % n], b = pts[(i + 1) % n]
            return CGPoint(x: (a.0 + b.0) / 2, y: (a.1 + b.1) / 2)
        }
        p.move(to: mid(n - 1))
        for i in 0..<n {
            p.addQuadCurve(to: mid(i), control: CGPoint(x: pts[i].0, y: pts[i].1))
        }
        p.closeSubpath()
        return p
    }
    public static func star(_ x: CGFloat, _ y: CGFloat, points: Int, outer: CGFloat, inner: CGFloat, rotation: CGFloat = -.pi / 2) -> CGPath {
        var pts: [(CGFloat, CGFloat)] = []
        for i in 0..<(points * 2) {
            let r = i % 2 == 0 ? outer : inner
            let a = rotation + CGFloat(i) * .pi / CGFloat(points)
            pts.append((x + cos(a) * r, y + sin(a) * r))
        }
        return poly(pts)
    }
    /// A leaf / petal pointing from (x1,y1) to (x2,y2) with the given half-width.
    public static func leaf(_ x1: CGFloat, _ y1: CGFloat, _ x2: CGFloat, _ y2: CGFloat, width: CGFloat) -> CGPath {
        let dx = x2 - x1, dy = y2 - y1
        let len = max(0.001, sqrt(dx * dx + dy * dy))
        let nx = -dy / len * width, ny = dx / len * width
        let mx = (x1 + x2) / 2, my = (y1 + y2) / 2
        let p = CGMutablePath()
        p.move(to: CGPoint(x: x1, y: y1))
        p.addQuadCurve(to: CGPoint(x: x2, y: y2), control: CGPoint(x: mx + nx * 1.3, y: my + ny * 1.3))
        p.addQuadCurve(to: CGPoint(x: x1, y: y1), control: CGPoint(x: mx - nx * 1.3, y: my - ny * 1.3))
        p.closeSubpath()
        return p
    }
    public static func rotated(_ path: CGPath, by angle: CGFloat, around c: (CGFloat, CGFloat)) -> CGPath {
        var t = CGAffineTransform(translationX: c.0, y: c.1).rotated(by: angle).translatedBy(x: -c.0, y: -c.1)
        return path.copy(using: &t) ?? path
    }

    // MARK: Painting

    /// Soft-shaded cartoon fill: light top-left, darker bottom-right, glossy highlight, ink outline.
    public func shade(_ path: CGPath, _ base: RGB, outline: Bool = true, gloss: Bool = true, lineWidth: CGFloat? = nil) {
        let box = path.boundingBoxOfPath
        ctx.saveGState()
        ctx.addPath(path)
        ctx.clip()
        let grad = CGGradient(colorsSpace: CGColorSpace(name: CGColorSpace.sRGB),
                              colors: [base.lighter(0.22).cg, base.cg, base.darker(0.28).cg] as CFArray,
                              locations: [0, 0.5, 1])!
        ctx.drawLinearGradient(grad, start: CGPoint(x: box.minX, y: box.minY), end: CGPoint(x: box.maxX, y: box.maxY), options: [.drawsBeforeStartLocation, .drawsAfterEndLocation])
        if gloss, box.width > 8, box.height > 8 {
            ctx.setFillColor(RGB.white.alpha(0.32).cg)
            ctx.addPath(Pen.ellipse(box.minX + box.width * 0.33, box.minY + box.height * 0.27, box.width * 0.2, box.height * 0.12))
            ctx.fillPath()
        }
        ctx.restoreGState()
        if outline { stroke(path, width: lineWidth ?? line) }
    }

    /// Erase to transparent (cut a see-through opening).
    public func punch(_ path: CGPath) {
        ctx.saveGState()
        ctx.setBlendMode(.clear)
        ctx.addPath(path)
        ctx.fillPath()
        ctx.restoreGState()
    }

    /// Simple smile or open mouth for guides.
    public func mouth(_ x: CGFloat, _ y: CGFloat, width w: CGFloat, open: Bool) {
        if open {
            shade(Pen.ellipse(x, y + 2, w * 0.38, w * 0.3), RGB(0x7A2E3A), gloss: false, lineWidth: line * 0.7)
            fill(Pen.ellipse(x, y + 2 + w * 0.12, w * 0.22, w * 0.1), RGB(0xF27A8A))
        } else {
            let m = CGMutablePath()
            m.move(to: CGPoint(x: x - w / 2, y: y))
            m.addQuadCurve(to: CGPoint(x: x + w / 2, y: y), control: CGPoint(x: x, y: y + w * 0.5))
            stroke(m, width: line * 0.8)
        }
    }

    public func fill(_ path: CGPath, _ c: RGB) {
        ctx.setFillColor(c.cg)
        ctx.addPath(path)
        ctx.fillPath()
    }

    public func stroke(_ path: CGPath, _ c: RGB = .ink, width: CGFloat? = nil) {
        ctx.setStrokeColor(c.cg)
        ctx.setLineWidth(width ?? line)
        ctx.setLineJoin(.round)
        ctx.setLineCap(.round)
        ctx.addPath(path)
        ctx.strokePath()
    }

    /// Thick outlined line (stems, legs, antennae).
    public func limb(_ pts: [(CGFloat, CGFloat)], _ c: RGB, width: CGFloat, curved: Bool = true) {
        let p = CGMutablePath()
        p.move(to: CGPoint(x: pts[0].0, y: pts[0].1))
        if curved && pts.count == 3 {
            p.addQuadCurve(to: CGPoint(x: pts[2].0, y: pts[2].1), control: CGPoint(x: pts[1].0, y: pts[1].1))
        } else {
            for q in pts.dropFirst() { p.addLine(to: CGPoint(x: q.0, y: q.1)) }
        }
        stroke(p, .ink, width: width + line * 1.6)
        stroke(p, c, width: width)
    }

    /// Cartoon eye looking slightly up (enemies walk toward the top of the screen).
    public func eye(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat, angry: Bool = false) {
        shade(Pen.circle(x, y, r), .white, gloss: false, lineWidth: line * 0.7)
        fill(Pen.circle(x, y - r * 0.25, r * 0.55), .ink)
        fill(Pen.circle(x - r * 0.2, y - r * 0.45, r * 0.18), .white)
        if angry {
            let p = CGMutablePath()
            p.move(to: CGPoint(x: x - r * 1.1, y: y - r * 1.3))
            p.addLine(to: CGPoint(x: x + r * 1.1, y: y - r * 0.8))
            stroke(p, width: line)
        }
    }

    /// Soft contact shadow under an object.
    public func groundShadow(_ x: CGFloat, _ y: CGFloat, _ rx: CGFloat, _ ry: CGFloat = 0) {
        fill(Pen.ellipse(x, y, rx, ry == 0 ? rx * 0.3 : ry), RGB.ink.alpha(0.22))
    }

    public func dots(_ pts: [(CGFloat, CGFloat)], r: CGFloat, _ c: RGB) {
        for p in pts { fill(Pen.circle(p.0, p.1, r), c) }
    }
}

/// Renders a drawing closure into a square bitmap.
public enum ArtRenderer {
    public static func image(pixels: Int, _ draw: (Pen) -> Void) -> CGImage? {
        guard let ctx = CGContext(data: nil, width: pixels, height: pixels, bitsPerComponent: 8, bytesPerRow: 0,
                                  space: CGColorSpace(name: CGColorSpace.sRGB)!,
                                  bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else { return nil }
        let s = CGFloat(pixels) / 100
        ctx.translateBy(x: 0, y: CGFloat(pixels))
        ctx.scaleBy(x: s, y: -s)
        ctx.setShouldAntialias(true)
        ctx.interpolationQuality = .high
        draw(Pen(ctx: ctx))
        return ctx.makeImage()
    }

    public static func image(pixels: Int, sprite: Sprite) -> CGImage? {
        image(pixels: pixels) { sprite.draw(in: $0) }
    }
}

extension ArtRenderer {
    /// The wide strip the player defends, drawn in a 700×100 design space.
    public static func baseImage(_ theme: ArtTheme, pixelsPerCell: Int) -> CGImage? {
        let w = pixelsPerCell * 7, h = pixelsPerCell
        guard let ctx = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0,
                                  space: CGColorSpace(name: CGColorSpace.sRGB)!,
                                  bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else { return nil }
        let s = CGFloat(pixelsPerCell) / 100
        ctx.translateBy(x: 0, y: CGFloat(h))
        ctx.scaleBy(x: s, y: -s)
        let p = Pen(ctx: ctx)
        switch theme {
        case .garden: GardenArt.base(p)
        case .outpost: OutpostArt.base(p)
        case .reef: ReefArt.base(p)
        }
        return ctx.makeImage()
    }
}
