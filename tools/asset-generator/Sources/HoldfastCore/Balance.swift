import Foundation

/// All tuning numbers in one place.
public enum Balance {
    public static let maxTier = 3
    /// Starting wall, left to right: a door in the middle and two windows.
    public static let startingWall: [WallKind] = [.wall, .window, .wall, .door, .wall, .window, .wall]

    // Economy
    public static let startingMoves = 9
    public static let movesPerDay = 5
    public static let startingHearts = 5
    public static let startingMaxHearts = 10
    public static let healPerRawSentry = 1

    /// Moves gained per tile beyond 3 in a single match, indexed by the matched tiles' tier.
    public static let extraTileBonus = [1, 2, 5]
    public static let extraTileBonusCache = [1, 3, 8]
    /// Moves gained when opening a cache, indexed by tier (index 0 unused: raw coins can't be opened).
    public static let cacheMoves = [0, 2, 6, 18]

    // Defenders. Index by tier (index 0 unused).
    public static let sentryInterval = [0, 0.9, 0.5, 0.28]
    public static let sentryDamage = 1.0
    public static let sentryRange = [0, 1, 1, 2]

    public static let launcherInterval = [0, 1.6, 0.9, 0.5]
    public static let launcherDamage = 2.0

    public static let lancerInterval = [0, 2.4, 1.3, 0.7]
    public static let lancerDamage = 3.0

    /// Fraction of speed removed while standing on a frost tile.
    public static let frostSlow = [0, 0.35, 0.55, 0.75]
    public static let bitingFrostDPS = 0.8

    // Enemies
    public static func hp(_ t: EnemyType, day: Int) -> Double {
        switch t {
        case .grunt: return 2 * toughness(day: day)
        case .runner: return 1 * toughness(day: day)
        case .brute: return 7 * toughness(day: day)
        case .boss: return 15 + 4 * Double(day)
        }
    }
    public static func speed(_ t: EnemyType) -> Double {
        switch t {
        case .grunt: return 0.9
        case .runner: return 1.7
        case .brute: return 0.55
        case .boss: return 0.45
        }
    }
    public static func damage(_ t: EnemyType) -> Int {
        switch t {
        case .grunt, .runner: return 1
        case .brute: return 2
        case .boss: return 3
        }
    }
    /// Damage removed from every hit (minimum 0.5 per hit).
    public static func armor(_ t: EnemyType) -> Double { t == .brute ? 1 : 0 }

    public static func speedScale(day: Int) -> Double { 1 + 0.03 * Double(day - 1) }
    /// Regular enemies get 6% more health every day.
    public static func toughness(day: Int) -> Double { 1 + 0.06 * Double(day - 1) }

    // Waves
    public static let bossEvery = 5
    public static func isBossDay(_ day: Int) -> Bool { day % bossEvery == 0 }
    public static func waveSize(day: Int) -> Int { Int(2 + 2.5 * Double(day)) }
    public static func waveDuration(day: Int) -> Double { 5 + 0.6 * Double(day) }
    public static func bossSplitCount(day: Int) -> Int { 3 + day / 3 }
}
