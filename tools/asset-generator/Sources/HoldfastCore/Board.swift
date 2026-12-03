import Foundation

public struct Board: Codable, Sendable, Equatable {
    public static let width = 7
    public static let height = 7

    private var cells: [Tile?]

    public init() { cells = Array(repeating: nil, count: Board.width * Board.height) }

    public static func inBounds(_ p: Pos) -> Bool { p.x >= 0 && p.y >= 0 && p.x < width && p.y < height }

    public subscript(_ p: Pos) -> Tile? {
        get { Board.inBounds(p) ? cells[p.y * Board.width + p.x] : nil }
        set { precondition(Board.inBounds(p)); cells[p.y * Board.width + p.x] = newValue }
    }

    public var allPositions: [Pos] {
        (0..<Board.height).flatMap { y in (0..<Board.width).map { x in Pos(x, y) } }
    }

    public func position(of id: Int) -> Pos? { allPositions.first { self[$0]?.id == id } }

    /// Groups of 3+ identical, mergeable tiles in a line. Overlapping lines (L/T shapes) form one group.
    public func findMatchGroups() -> [Set<Pos>] {
        var runs: [[Pos]] = []
        for horizontal in [true, false] {
            let outer = horizontal ? Board.height : Board.width
            let inner = horizontal ? Board.width : Board.height
            for o in 0..<outer {
                var run: [Pos] = []
                for i in 0...inner {
                    let p = horizontal ? Pos(i, o) : Pos(o, i)
                    let tile = i < inner ? self[p] : nil
                    if let t = tile, t.tier < Balance.maxTier, let first = run.first, let f = self[first], f.matches(t) {
                        run.append(p)
                    } else {
                        if run.count >= 3 { runs.append(run) }
                        run = (tile.map { $0.tier < Balance.maxTier } ?? false) ? [p] : []
                    }
                }
            }
        }
        // Merge runs that share a cell.
        var groups: [Set<Pos>] = []
        for run in runs {
            var merged = Set(run)
            groups.removeAll { g in
                if !g.isDisjoint(with: merged) { merged.formUnion(g); return true }
                return false
            }
            groups.append(merged)
        }
        return groups.sorted { ($0.map(\.y).max()!, $0.map(\.x).min()!) > ($1.map(\.y).max()!, $1.map(\.x).min()!) }
    }
}
