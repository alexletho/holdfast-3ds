import Foundation

/// The whole game, with no UI. Deterministic for a given seed, and Codable so a run can be saved mid-game.
public struct GameModel: Codable, Sendable {
    public private(set) var board = Board()
    /// The next tile that will drop into each column. It sits in the wall (row -1): hidden behind a wall,
    /// visible through a window, visible and usable through a door.
    public private(set) var nextDrops: [Tile] = []
    public private(set) var wall: [WallKind] = Balance.startingWall
    public private(set) var day = 1
    public private(set) var moves = Balance.startingMoves
    public private(set) var hearts = Balance.startingHearts
    public private(set) var maxHearts = Balance.startingMaxHearts
    public private(set) var phase: Phase = .day
    public private(set) var enemies: [Enemy] = []
    /// Tonight's attack, known in advance so the player can prepare the right columns.
    public private(set) var wavePlan: [PlannedSpawn] = []
    public private(set) var perks: [Perk] = []
    public private(set) var nightTime: Double = 0

    private var rng: SeededRNG
    private var nextID = 1
    private var pendingSpawns: [PlannedSpawn] = []
    private var cooldowns: [Int: Double] = [:]

    public init(seed: UInt64) {
        rng = SeededRNG(seed: seed)
        for _ in 0..<Board.width { nextDrops.append(makeRawTile()) }
        fillInitialBoard()
        // Don't start with a match sitting in a door.
        for x in 0..<Board.width where wall[x] == .door {
            while !findGroups().isEmpty { nextDrops[x].kind = Kind.allCases.randomElement(using: &rng)! }
        }
        planWave()
    }

    /// Test hook: start from a hand-made board.
    public init(seed: UInt64, board: Board) {
        rng = SeededRNG(seed: seed)
        self.board = board
        nextID = (board.allPositions.compactMap { board[$0]?.id }.max() ?? 0) + 1000
        for _ in 0..<Board.width { nextDrops.append(makeRawTile()) }
        planWave()
    }

    // MARK: - Queries

    public func has(_ perk: Perk) -> Bool { perks.contains(perk) }

    /// The row inside the wall where door/window tiles sit.
    public static let wallRow = -1

    /// Tile at a board cell or a wall slot (row -1).
    public func tile(at p: Pos) -> Tile? {
        if p.y == GameModel.wallRow { return (0..<Board.width).contains(p.x) ? nextDrops[p.x] : nil }
        return board[p]
    }
    public func count(_ perk: Perk) -> Int { perks.filter { $0 == perk }.count }

    /// Tonight's attackers grouped by the column they come up.
    public var previewByColumn: [Int: [EnemyType]] {
        Dictionary(grouping: wavePlan, by: \.column).mapValues { $0.map(\.type) }
    }

    public var movesPerDay: Int { Balance.movesPerDay + 2 * count(.extraMoves) }

    /// A good swap to suggest: one that makes a match, preferring higher levels and bigger matches.
    public func hint() -> (from: Pos, dir: Dir)? {
        var best: (Pos, Dir, Int)?
        for p in board.allPositions {
            for d in [Dir.right, .down] {
                let q = p.moved(d)
                guard Board.inBounds(q), let a = board[p], let b = board[q], !a.matches(b) else { continue }
                var trial = board
                trial[p] = b
                trial[q] = a
                let groups = trial.findMatchGroups()
                guard !groups.isEmpty else { continue }
                let score = groups.reduce(0) { sum, g in
                    let t = trial[g.first!]!
                    return sum + g.count * 10 + t.tier * 40 + (t.isRaw && t.kind != .cache ? 5 : 0)
                }
                if best == nil || score > best!.2 { best = (p, d, score) }
            }
        }
        return best.map { ($0.0, $0.1) }
    }

    public func sentryRange(tier: Int) -> Int { Balance.sentryRange[tier] + (has(.longSentries) ? 1 : 0) }

    public func interval(for t: Tile) -> Double {
        switch t.kind {
        case .sentry: return Balance.sentryInterval[t.tier]
        case .launcher: return Balance.launcherInterval[t.tier]
        case .lancer: return Balance.lancerInterval[t.tier] * (has(.quickLancers) ? 0.65 : 1)
        default: return .infinity
        }
    }

    // MARK: - Day actions

    /// Drag the tile at `from` one step in `dir`. Swaps with the neighbour; off the top edge heals (raw sentry
    /// material only); off the other edges throws a raw tile away.
    public mutating func move(from: Pos, _ dir: Dir) throws -> [BoardEvent] {
        guard phase == .day else { throw MoveError.notDay }
        guard moves > 0 else { throw MoveError.noMoves }
        // Dragging a door tile down into the board.
        if from.y == GameModel.wallRow {
            guard (0..<Board.width).contains(from.x), wall[from.x] == .door else { throw MoveError.notADoor }
            guard dir == .down else { throw MoveError.cannotLeaveBoard }
            return try swapThroughDoor(from.x)
        }
        guard let a = board[from] else { throw MoveError.empty }
        let to = from.moved(dir)
        var events: [BoardEvent] = []

        if !Board.inBounds(to) {
            if dir == .up && wall[from.x] == .door {
                return try swapThroughDoor(from.x)
            }
            if dir == .up {
                guard a.kind == .sentry, a.isRaw else { throw MoveError.cannotLeaveBoard }
                guard hearts < maxHearts else { throw MoveError.heartsFull }
                board[from] = nil
                moves -= 1
                hearts = min(maxHearts, hearts + Balance.healPerRawSentry)
                events.append(.remove(id: a.id, style: .heal))
                events.append(.heal(amount: Balance.healPerRawSentry))
            } else {
                guard a.isRaw else { throw MoveError.cannotLeaveBoard }
                board[from] = nil
                moves -= 1
                events.append(.remove(id: a.id, style: .discard))
            }
            events += settle(prefer: [])
            return events
        }

        guard let b = board[to] else { throw MoveError.empty }
        guard !a.matches(b) else { throw MoveError.sameTile }
        board[from] = b
        board[to] = a
        moves -= 1
        events.append(.swap(aID: a.id, aTo: to, bID: b.id, bTo: from))
        events += settle(prefer: [a.id, b.id])
        return events
    }

    /// Swap the top tile of a door column with the tile waiting in the door.
    private mutating func swapThroughDoor(_ x: Int) throws -> [BoardEvent] {
        let top = Pos(x, 0), slot = Pos(x, GameModel.wallRow)
        guard let a = board[top] else { throw MoveError.empty }
        let b = nextDrops[x]
        guard !a.matches(b) else { throw MoveError.sameTile }
        board[top] = b
        nextDrops[x] = a
        moves -= 1
        var events: [BoardEvent] = [.swap(aID: a.id, aTo: slot, bID: b.id, bTo: top)]
        events += settle(prefer: [a.id, b.id])
        return events
    }

    /// Board matches plus vertical matches that run through an open door.
    func findGroups() -> [Set<Pos>] {
        var groups = board.findMatchGroups()
        for x in 0..<Board.width where wall[x] == .door {
            let d = nextDrops[x]
            guard d.tier < Balance.maxTier else { continue }
            var run: Set<Pos> = [Pos(x, GameModel.wallRow)]
            var y = 0
            while let t = board[Pos(x, y)], t.matches(d) { run.insert(Pos(x, y)); y += 1 }
            guard run.count >= 3 else { continue }
            groups.removeAll { g in
                if !g.isDisjoint(with: run) { run.formUnion(g); return true }
                return false
            }
            groups.append(run)
        }
        return groups
    }

    /// Tap a cache to cash it in for moves. Free action.
    public mutating func openCache(at p: Pos) throws -> [BoardEvent] {
        guard phase == .day else { throw MoveError.notDay }
        guard let t = board[p], t.kind == .cache, t.tier > 0 else { throw MoveError.empty }
        var gain = Balance.cacheMoves[t.tier]
        if has(.richCaches) { gain = Int((Double(gain) * 1.5).rounded()) }
        board[p] = nil
        moves += gain
        var events: [BoardEvent] = [.remove(id: t.id, style: .open), .bonus(moves: gain, at: p, reason: .cache)]
        events += settle(prefer: [])
        return events
    }

    /// End the day early (unused moves carry over) and start the night.
    public mutating func endDay() {
        guard phase == .day else { return }
        phase = .night
        nightTime = 0
        enemies = []
        pendingSpawns = wavePlan.sorted { $0.time < $1.time }
        cooldowns = [:]
        for p in board.allPositions {
            if let t = board[p], t.isDefender { cooldowns[t.id] = interval(for: t) * 0.3 }
        }
    }

    public mutating func choosePerk(_ perk: Perk) -> [BoardEvent] {
        guard case .choosingPerk(let offered) = phase, offered.contains(perk) else { return [] }
        perks.append(perk)
        var events: [BoardEvent] = []
        switch perk {
        case .fortify:
            maxHearts += 2
            let healed = maxHearts - hearts
            hearts = maxHearts
            events.append(.heal(amount: healed))
        case .newDoor, .newWindow:
            let order = [3, 2, 4, 1, 5, 0, 6]
            if let x = order.first(where: { wall[$0] == .wall }) {
                wall[x] = perk == .newDoor ? .door : .window
                events.append(.wallChanged(column: x))
                if perk == .newDoor { events += settle(prefer: []) }
            }
        case .reinforcements:
            var raws = board.allPositions.filter { board[$0]?.isRaw == true }
            raws.shuffle(using: &rng)
            let kinds: [Kind] = [.sentry, .launcher, .lancer]
            for p in raws.prefix(2) {
                guard var t = board[p] else { continue }
                t.kind = kinds.randomElement(using: &rng)!
                t.tier = 2
                board[p] = t
                events.append(.upgraded(id: t.id, at: p, kind: t.kind, tier: t.tier))
            }
            events += settle(prefer: [])
        default:
            break
        }
        beginDay()
        return events
    }

    // MARK: - Night simulation

    public mutating func stepNight(_ dt: Double) -> [CombatEvent] {
        guard phase == .night else { return [] }
        var events: [CombatEvent] = []
        nightTime += dt

        while let s = pendingSpawns.first, s.time <= nightTime {
            pendingSpawns.removeFirst()
            spawnEnemy(s.type, column: s.column, y: Double(Board.height) + 0.6)
        }

        let scale = Balance.speedScale(day: day)
        for i in enemies.indices {
            var e = enemies[i]
            var speed = Balance.speed(e.type) * scale
            e.slowed = false
            if let r = e.row, let t = board[Pos(e.column, r)], t.kind == .frost, t.tier > 0 {
                speed *= 1 - Balance.frostSlow[t.tier]
                e.slowed = true
                if has(.bitingFrost) { e.hp -= Balance.bitingFrostDPS * dt }
            }
            e.y -= speed * dt
            e.hitFlash = max(0, e.hitFlash - dt)
            enemies[i] = e
        }

        // Enemies that reach the base hurt it and leave.
        enemies.removeAll { e in
            guard e.y <= -0.2 else { return false }
            let dmg = Balance.damage(e.type) * (wall[e.column] == .door ? 2 : 1)
            hearts -= dmg
            events.append(.baseHit(column: e.column, damage: dmg))
            return true
        }
        if hearts <= 0 {
            hearts = 0
            phase = .gameOver
            return events
        }

        // Defenders fire.
        for p in board.allPositions {
            guard let t = board[p], t.isDefender else { continue }
            var cd = (cooldowns[t.id] ?? 0) - dt
            if cd <= 0 {
                let targets = pickTargets(for: t, at: p)
                if targets.isEmpty {
                    cd = 0
                } else {
                    let base = t.kind == .sentry ? Balance.sentryDamage : (t.kind == .launcher ? Balance.launcherDamage : Balance.lancerDamage)
                    for idx in targets {
                        let dmg = max(0.5, base - Balance.armor(enemies[idx].type))
                        enemies[idx].hp -= dmg
                        enemies[idx].hitFlash = 0.15
                    }
                    events.append(.shot(from: p, kind: t.kind, tier: t.tier, targetIDs: targets.map { enemies[$0].id }))
                    cd = interval(for: t)
                }
            }
            cooldowns[t.id] = cd
        }

        // Deaths (bosses burst into smaller enemies).
        let dead = enemies.filter { $0.hp <= 0 }
        enemies.removeAll { $0.hp <= 0 }
        for e in dead {
            events.append(.died(id: e.id, type: e.type, x: e.column, y: e.y))
            if e.type == .boss {
                for i in 0..<Balance.bossSplitCount(day: day) {
                    let col = min(Board.width - 1, max(0, e.column + (i % 3) - 1))
                    spawnEnemy(.grunt, column: col, y: e.y + 0.3 + Double(i) * 0.25)
                }
            }
        }

        if pendingSpawns.isEmpty && enemies.isEmpty {
            endNight()
            events.append(.nightOver)
        }
        return events
    }

    // MARK: - Internals

    private mutating func makeRawTile() -> Tile {
        defer { nextID += 1 }
        return Tile(id: nextID, kind: Kind.allCases.randomElement(using: &rng)!, tier: 0)
    }

    private mutating func fillInitialBoard() {
        for p in board.allPositions {
            var t = makeRawTile()
            let neighbours = [board[Pos(p.x - 1, p.y)], board[Pos(p.x - 2, p.y)], board[Pos(p.x, p.y - 1)], board[Pos(p.x, p.y - 2)]]
            let makesRun: (Tile) -> Bool = { t in
                let h = neighbours[0].map(t.matches) == true && neighbours[1].map(t.matches) == true
                let v = neighbours[2].map(t.matches) == true && neighbours[3].map(t.matches) == true
                return h || v
            }
            while makesRun(t) { t.kind = Kind.allCases.randomElement(using: &rng)! }
            board[p] = t
        }
        // A starting defender so the first night is survivable.
        if var t = board[Pos(3, 2)] {
            t.kind = .sentry
            t.tier = 1
            board[Pos(3, 2)] = t
        }
    }

    /// Drop tiles, merge matches, refill, repeat until stable.
    private mutating func settle(prefer: [Int]) -> [BoardEvent] {
        var events: [BoardEvent] = []
        let initialFalls = applyGravity()
        if !initialFalls.isEmpty { events.append(.step(merges: [], falls: initialFalls)) }

        var totalGroups = 0
        var prefer = prefer
        while true {
            let groups = findGroups()
            if groups.isEmpty { break }
            totalGroups += groups.count
            var merges: [MergeEvent] = []
            var bonuses: [BoardEvent] = []
            for g in groups {
                // The merged piece always lands on the board (never inside the wall).
                let ordered = g.sorted { ($0.y, -$0.x) > ($1.y, -$1.x) }
                let onBoard = ordered.filter { $0.y >= 0 }
                let target = onBoard.first { prefer.contains(board[$0]!.id) } ?? onBoard[0]
                let consumed = ordered.filter { $0 != target }.map { self.tile(at: $0)!.id }
                var tile = board[target]!
                let oldTier = tile.tier
                for p in ordered where p != target {
                    if p.y == GameModel.wallRow { nextDrops[p.x] = makeRawTile() } else { board[p] = nil }
                }
                tile.tier += 1
                board[target] = tile
                merges.append(MergeEvent(targetID: tile.id, consumedIDs: consumed, at: target, kind: tile.kind, newTier: tile.tier))

                let extra = g.count - 3
                if extra > 0 {
                    let table = tile.kind == .cache ? Balance.extraTileBonusCache : Balance.extraTileBonus
                    let gain = extra * table[oldTier]
                    moves += gain
                    bonuses.append(.bonus(moves: gain, at: target, reason: .bigMatch))
                }
            }
            prefer = []
            let falls = applyGravity()
            events.append(.step(merges: merges, falls: falls))
            events += bonuses
        }
        if totalGroups > 2 {
            let gain = totalGroups - 2
            moves += gain
            events.append(.bonus(moves: gain, at: nil, reason: .combo(totalGroups)))
        }
        return events
    }

    /// Tiles fall toward the enemy side; new tiles drop in behind the base.
    private mutating func applyGravity() -> [FallEvent] {
        var falls: [FallEvent] = []
        for x in 0..<Board.width {
            var writeY = Board.height - 1
            for y in stride(from: Board.height - 1, through: 0, by: -1) {
                guard let t = board[Pos(x, y)] else { continue }
                if y != writeY {
                    board[Pos(x, writeY)] = t
                    board[Pos(x, y)] = nil
                    falls.append(FallEvent(tile: t, from: Pos(x, y), spawnOffset: 0, to: Pos(x, writeY)))
                }
                writeY -= 1
            }
            let empty = writeY + 1
            for y in stride(from: writeY, through: 0, by: -1) {
                let t = nextDrops[x]
                nextDrops[x] = makeRawTile()
                board[Pos(x, y)] = t
                falls.append(FallEvent(tile: t, from: nil, spawnOffset: empty - y, to: Pos(x, y)))
            }
        }
        return falls
    }

    private func pickTargets(for t: Tile, at p: Pos) -> [Int] {
        let alive = enemies.indices.filter { enemies[$0].hp > 0 && enemies[$0].row != nil }
        let closestToBase: (Int, Int) -> Bool = { enemies[$0].y < enemies[$1].y }
        switch t.kind {
        case .sentry:
            let r = sentryRange(tier: t.tier)
            let inRange = alive.filter { abs(enemies[$0].column - p.x) <= r && abs(enemies[$0].row! - p.y) <= r }
            return inRange.min(by: closestToBase).map { [$0] } ?? []
        case .launcher:
            let inRow = alive.filter { enemies[$0].row == p.y }
            if has(.piercingLaunchers) { return inRow }
            return inRow.min { abs(enemies[$0].column - p.x) < abs(enemies[$1].column - p.x) }.map { [$0] } ?? []
        case .lancer:
            let inCol = alive.filter { enemies[$0].column == p.x }
            return inCol.min(by: closestToBase).map { [$0] } ?? []
        default:
            return []
        }
    }

    private mutating func spawnEnemy(_ type: EnemyType, column: Int, y: Double) {
        let hp = Balance.hp(type, day: day)
        enemies.append(Enemy(id: nextID, type: type, column: column, y: y, hp: hp, maxHP: hp))
        nextID += 1
    }

    private mutating func endNight() {
        if Balance.isBossDay(day) {
            var pool = Perk.allCases.filter { !($0.unique && perks.contains($0)) }
            if !wall.contains(.wall) { pool.removeAll { $0 == .newDoor || $0 == .newWindow } }
            pool.shuffle(using: &rng)
            phase = .choosingPerk(Array(pool.prefix(3)))
        } else {
            beginDay()
        }
    }

    private mutating func beginDay() {
        day += 1
        moves += movesPerDay
        planWave()
        phase = .day
    }

    private mutating func planWave() {
        var count = Balance.waveSize(day: day)
        let duration = Balance.waveDuration(day: day)
        var plan: [PlannedSpawn] = []
        if Balance.isBossDay(day) {
            count /= 2
            plan.append(PlannedSpawn(time: 1.0, type: .boss, column: Int.random(in: 1..<(Board.width - 1), using: &rng)))
        }
        let runnerShare = day >= 2 ? min(0.3, 0.1 + 0.02 * Double(day)) : 0
        let bruteShare = day >= 4 ? min(0.28, 0.06 + 0.018 * Double(day)) : 0
        for i in 0..<count {
            let roll = Double.random(in: 0..<1, using: &rng)
            let type: EnemyType = roll < bruteShare ? .brute : (roll < bruteShare + runnerShare ? .runner : .grunt)
            let time = duration * Double(i) / Double(max(1, count)) + Double.random(in: 0..<0.5, using: &rng)
            plan.append(PlannedSpawn(time: time, type: type, column: Int.random(in: 0..<Board.width, using: &rng)))
        }
        wavePlan = plan.sorted { $0.time < $1.time }
    }
}
