//
// Test suite for the Rubik's Cube solver.
// Verifies: cube models stay in sync, move/invert correctness, solver
// correctness (DFS, BFS, IDDFS, IDA*) and pattern-database round-trips.
//

#include "../bits-stdc++.h"
#include "../Model/RubiksCube3dArray.cpp"
#include "../Model/RubiksCube1dArray.cpp"
#include "../Model/RubiksCubeBitboard.cpp"
#include "../Solver/DFSSolver.h"
#include "../Solver/BFSSolver.h"
#include "../Solver/IDDFSSolver.h"
#include "../Solver/IDAstarSolver.h"
#include "../PatternDatabases/CornerDBMaker.h"

using namespace std;

// Unbuffered progress markers — stdout is block-buffered on CI pipes.
#define PROGRESS(msg) do { std::cerr << "[progress] " << msg << std::endl; } while (0)

static int testsRun = 0;
static int testsFailed = 0;

#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        testsRun++;                                                             \
        if (!(cond)) {                                                          \
            testsFailed++;                                                      \
            cout << "[FAIL] " << msg << " (line " << __LINE__ << ")\n";         \
        }                                                                       \
    } while (0)

// Deterministic pseudo-random move sequence (same for every model).
static vector<RubiksCube::MOVE> makeSequence(unsigned len, unsigned seed) {
    vector<RubiksCube::MOVE> seq;
    srand(seed);
    for (unsigned i = 0; i < len; i++)
        seq.push_back(static_cast<RubiksCube::MOVE>(rand() % 18));
    return seq;
}

static void applyAll(RubiksCube &cube, const vector<RubiksCube::MOVE> &seq) {
    for (auto m : seq) cube.move(m);
}

// ---------------------------------------------------------------------------
// 1. Model consistency: all three representations must agree after random moves
// ---------------------------------------------------------------------------
static void testModelConsistency() {
    cout << "== Model consistency ==\n";
    PROGRESS("model consistency");
    for (unsigned seed = 1; seed <= 25; seed++) {
        auto seq = makeSequence(50, seed);
        RubiksCube3dArray c3;
        RubiksCube1dArray c1;
        RubiksCubeBitboard cb;
        applyAll(c3, seq);
        applyAll(c1, seq);
        applyAll(cb, seq);

        bool equal = true;
        for (int f = 0; f < 6 && equal; f++)
            for (int r = 0; r < 3 && equal; r++)
                for (int col = 0; col < 3 && equal; col++) {
                    auto face = static_cast<RubiksCube::FACE>(f);
                    equal = c3.getColor(face, r, col) == c1.getColor(face, r, col) &&
                            c3.getColor(face, r, col) == cb.getColor(face, r, col);
                }
        CHECK(equal, "models disagree after 50 random moves (seed " << seed << ")");
        CHECK(c3.isSolved() == c1.isSolved() && c1.isSolved() == cb.isSolved(),
              "isSolved disagrees (seed " << seed << ")");
    }
}

// ---------------------------------------------------------------------------
// 2. Move / invert / corner helpers
// ---------------------------------------------------------------------------
static void testMoveInvert() {
    cout << "== Move & invert ==\n";
    PROGRESS("move & invert");
    for (int m = 0; m < 18; m++) {
        auto move = static_cast<RubiksCube::MOVE>(m);
        RubiksCubeBitboard cube;
        applyAll(cube, makeSequence(20, 77));
        RubiksCubeBitboard copy = cube;
        cube.move(move);
        cube.invert(move);
        CHECK(cube == copy, "move+invert must restore state: " << RubiksCube::getMove(move));
        cube.move(move);
        cube.move(move);
        cube.invert(move);
        cube.invert(move);
        CHECK(cube == copy, "2x move + 2x invert must restore: " << RubiksCube::getMove(move));
    }

    // Every corner index/orientation must be valid on random states.
    for (unsigned seed = 1; seed <= 25; seed++) {
        RubiksCubeBitboard cube;
        applyAll(cube, makeSequence(30, seed));
        bool ok = true;
        for (uint8_t c = 0; c < 8; c++) {
            ok = ok && cube.getCornerIndex(c) < 8 && cube.getCornerOrientation(c) < 3;
        }
        CHECK(ok, "corner index/orientation out of range (seed " << seed << ")");
    }

    // Solved cube: corner index must be a valid DB entry.
    RubiksCubeBitboard solved;
    CornerPatternDatabase db;
    CHECK(db.getDatabaseIndex(solved) < 88179840, "solved cube corner index within DB range");
}

// ---------------------------------------------------------------------------
// 3. Solvers
// ---------------------------------------------------------------------------
static void testSolvers() {
    cout << "== Solvers ==\n";
    PROGRESS("solvers: dfs");

    // --- DFS: shuffle exactly `d` moves, DFS with depth >= d always succeeds ---
    for (int d = 1; d <= 5; d++) {
        RubiksCubeBitboard cube;
        auto shuffle = makeSequence(d, 100 + d);
        applyAll(cube, shuffle);
        DFSSolver<RubiksCubeBitboard, HashBitboard> dfs(cube, d);
        auto sol = dfs.solve();
            CHECK(dfs.rubiksCube.isSolved(), "DFS must solve " << d << "-move shuffle");
    }
    PROGRESS("solvers: bfs");

    // --- BFS: shuffle 4 moves, verify optimal solution ---
    // BFS stores every state within the shuffle's depth (a 6-move ball is
    // ~8M states / several GB — fine locally, too heavy for CI's 2-core runner).
    {
        RubiksCubeBitboard cube;
        applyAll(cube, makeSequence(4, 555));
        BFSSolver<RubiksCubeBitboard, HashBitboard> bfs(cube);
        auto sol = bfs.solve();
        CHECK(bfs.rubiksCube.isSolved(), "BFS must solve 4-move shuffle");
        CHECK(sol.size() <= 4, "BFS solution must be optimal (<=4 moves)");
    }
    PROGRESS("solvers: iddfs");

    // --- IDDFS: shuffle 5 moves, verify solution (bounded worst case for CI) ---
    {
        RubiksCubeBitboard cube;
        applyAll(cube, makeSequence(5, 321));
        IDDFSSolver<RubiksCubeBitboard, HashBitboard> iddfs(cube, 5);
        auto sol = iddfs.solve();
        CHECK(iddfs.rubiksCube.isSolved(), "IDDFS must solve 5-move shuffle");
    }
}

// ---------------------------------------------------------------------------
// 4. Pattern database: build, persist, reload, IDA*
// ---------------------------------------------------------------------------
static void testPatternDatabase() {
    cout << "== Corner pattern database ==\n";
    const string dbPath = "Databases/test_cornerDB.txt";

    filesystem::create_directories("Databases");  // fresh checkouts have no Databases/

    // CI_QUICK=1: shallow database + shallow IDA* checks so CI finishes in seconds.
    // Default (local): full depth-8 database (~1 min build) and deeper searches.
    bool quick = getenv("CI_QUICK") != nullptr;
    int dbDepth = quick ? 5 : 8;
    PROGRESS("pattern db: build depth " << dbDepth);

    {
        CornerDBMaker maker(dbPath, 0x99);
        maker.bfsAndStore(dbDepth);
    }
    PROGRESS("pattern db: built");

    // Reload and sanity check.
    {
        PROGRESS("pattern db: reload");
        RubiksCubeBitboard solved;
        IDAstarSolver<RubiksCubeBitboard, HashBitboard> probe(solved, dbPath);
        // If fromFile failed the constructor would have thrown; reaching here is success.
        CHECK(true, "database file loads");
        CHECK(probe.isDbLoaded(), "database must report loaded state");
    }

    // --- IDA* end-to-end on several shuffles ---
    // Shallow scrambles only in quick mode: with a depth-5 database the corner
    // heuristic weakens beyond ~5 moves and IDA* becomes exponentially slower.
    vector<int> idaDepths = quick ? vector<int>{5} : vector<int>{5, 9, 13};
    for (int d : idaDepths) {
        PROGRESS("IDA* depth " << d);
        RubiksCubeBitboard cube;
        applyAll(cube, makeSequence(d, 900 + d));
        IDAstarSolver<RubiksCubeBitboard, HashBitboard> ida(cube, dbPath);
        auto sol = ida.solve();
        CHECK(ida.rubiksCube.isSolved(), "IDA* must solve " << d << "-move shuffle");
    }

    remove(dbPath.c_str());
}

int main() {
    cout << "Running Rubik's Cube solver test suite...\n\n";
    testModelConsistency();
    testMoveInvert();
    testSolvers();
    testPatternDatabase();

    cout << "\n" << testsRun << " checks run, " << testsFailed << " failed\n";
    return testsFailed == 0 ? 0 : 1;
}
