import Foundation

public struct MergeEvent: Sendable, Equatable {
    public let targetID: Int
    public let consumedIDs: [Int]
    public let at: Pos
    public let kind: Kind
    public let newTier: Int
}

public struct FallEvent: Sendable, Equatable {
    public let tile: Tile
    /// nil when the tile is new and drops in from behind the base.
    public let from: Pos?
    /// For new tiles: how many rows above the board it starts (1 = just above row 0).
    public let spawnOffset: Int
    public let to: Pos
}

/// Everything the scene needs to animate the result of one player action, in order.
public enum BoardEvent: Sendable, Equatable {
    case swap(aID: Int, aTo: Pos, bID: Int, bTo: Pos)
    case remove(id: Int, style: RemoveStyle)
    case step(merges: [MergeEvent], falls: [FallEvent])
    case bonus(moves: Int, at: Pos?, reason: BonusReason)
    case heal(amount: Int)
    case upgraded(id: Int, at: Pos, kind: Kind, tier: Int)
    /// A wall column changed (e.g. a reward opened a door).
    case wallChanged(column: Int)
}

public enum RemoveStyle: Sendable, Equatable { case discard, heal, open }
public enum BonusReason: Sendable, Equatable { case bigMatch, combo(Int), cache }

public enum CombatEvent: Sendable, Equatable {
    case shot(from: Pos, kind: Kind, tier: Int, targetIDs: [Int])
    case died(id: Int, type: EnemyType, x: Int, y: Double)
    case baseHit(column: Int, damage: Int)
    case nightOver
}

public enum MoveError: Error, Equatable {
    case notDay, noMoves, empty, sameTile, cannotLeaveBoard, heartsFull, notADoor
}
