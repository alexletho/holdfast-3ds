import Foundation

/// The five tile families. Each raw tile (tier 0) merges into a tier-1 piece of its family.
public enum Kind: Int, CaseIterable, Codable, Sendable {
    /// Shoots every enemy in the surrounding square.
    case sentry
    /// Shoots along its own row.
    case launcher
    /// Shoots along its own column.
    case lancer
    /// Slows enemies walking over it.
    case frost
    /// Tap to open for extra moves.
    case cache
}

public struct Tile: Equatable, Hashable, Codable, Sendable {
    public let id: Int
    public var kind: Kind
    /// 0 = raw resource, 1...Balance.maxTier = built piece.
    public var tier: Int

    public init(id: Int, kind: Kind, tier: Int) {
        self.id = id
        self.kind = kind
        self.tier = tier
    }

    /// Two tiles match when they share family and tier.
    public func matches(_ other: Tile) -> Bool { kind == other.kind && tier == other.tier }

    public var isRaw: Bool { tier == 0 }
    public var isDefender: Bool { tier > 0 && (kind == .sentry || kind == .launcher || kind == .lancer) }
}

/// Grid coordinate. `y == 0` is the row next to the base; larger `y` is closer to where enemies arrive.
public struct Pos: Hashable, Codable, Sendable, CustomStringConvertible {
    public var x: Int
    public var y: Int
    public init(_ x: Int, _ y: Int) { self.x = x; self.y = y }
    public func moved(_ d: Dir) -> Pos { Pos(x + d.dx, y + d.dy) }
    public var description: String { "(\(x),\(y))" }
}

public enum Dir: CaseIterable, Sendable {
    case up, down, left, right
    public var dx: Int { self == .left ? -1 : (self == .right ? 1 : 0) }
    public var dy: Int { self == .up ? -1 : (self == .down ? 1 : 0) }
}

/// What sits in each column of the wall the player defends.
/// The wall holds the next tile for its column: a wall hides it, a window shows it,
/// a door shows it *and* lets you use it (swap it in, match through it). Doors are weaker: hits there count double.
public enum WallKind: String, Codable, Sendable, CaseIterable {
    case wall, window, door
}

public enum EnemyType: String, Codable, Sendable, CaseIterable {
    case grunt, runner, brute, boss
}

public struct Enemy: Codable, Sendable, Equatable {
    public let id: Int
    public let type: EnemyType
    public let column: Int
    /// Continuous row position. Starts below the board and walks toward the base (y decreases).
    public var y: Double
    public var hp: Double
    public let maxHP: Double
    public var slowed: Bool = false
    public var hitFlash: Double = 0

    /// The board row the enemy is standing in, or nil while still off the board.
    public var row: Int? {
        let r = Int(floor(y))
        return (r >= 0 && r < Board.height) ? r : nil
    }
}

public struct PlannedSpawn: Codable, Sendable, Equatable {
    public let time: Double
    public let type: EnemyType
    public let column: Int
}

public enum Perk: String, Codable, Sendable, CaseIterable {
    case extraMoves, fortify, longSentries, piercingLaunchers, quickLancers, bitingFrost, richCaches, reinforcements, newDoor, newWindow

    public var title: String {
        switch self {
        case .extraMoves: return "Long Days"
        case .fortify: return "Fortify"
        case .longSentries: return "Watchful Eyes"
        case .piercingLaunchers: return "Piercing Shots"
        case .quickLancers: return "Quick Draw"
        case .bitingFrost: return "Biting Frost"
        case .richCaches: return "Deep Pockets"
        case .reinforcements: return "Reinforcements"
        case .newDoor: return "Open a Door"
        case .newWindow: return "Cut a Window"
        }
    }

    public var detail: String {
        switch self {
        case .extraMoves: return "+2 moves every day."
        case .fortify: return "+2 max hearts and heal fully."
        case .longSentries: return "Area defenders reach 1 tile further."
        case .piercingLaunchers: return "Row defenders hit every enemy in the row."
        case .quickLancers: return "Column defenders fire 35% faster."
        case .bitingFrost: return "Slowing tiles also deal damage."
        case .richCaches: return "Caches give 50% more moves."
        case .reinforcements: return "Two random raw tiles become tier-2 defenders."
        case .newDoor: return "Turn a wall into a door: see and use the next tile there (but hits there count double)."
        case .newWindow: return "Turn a wall into a window: see the next tile that drops there."
        }
    }

    /// Perks that only make sense once.
    public var unique: Bool { ![.extraMoves, .fortify, .reinforcements, .newDoor, .newWindow].contains(self) }
}

public enum Phase: Codable, Sendable, Equatable {
    case day
    case night
    case choosingPerk([Perk])
    case gameOver
}
