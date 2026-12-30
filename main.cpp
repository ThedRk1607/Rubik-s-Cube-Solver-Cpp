//
// Rubik's Cube Solver — interactive demo.
//
// Supports three cube representations (3D array, 1D array, bitboard) and four
// solvers: DFS, BFS, IDDFS and IDA* (with a corner pattern database).
//

#include "bits-stdc++.h"
#include "Model/RubiksCubeBitboard.cpp"
#include "Solver/DFSSolver.h"
#include "Solver/BFSSolver.h"
#include "Solver/IDDFSSolver.h"
#include "Solver/IDAstarSolver.h"
#include "PatternDatabases/CornerDBMaker.h"

using namespace std;

// Location of the corner pattern database, resolved next to the executable
// (<project>/build/rubiks_cube_solver) so the solver works from any directory.
static string DB_PATH;

static void resolveDbPath(int argc, char *argv[]) {
    const string fileName = "cornerDB.txt";
    try {
        filesystem::path exe = filesystem::weakly_canonical(
                filesystem::absolute(argc > 0 ? argv[0] : "rubiks_cube_solver"));
        DB_PATH = (exe.parent_path().parent_path() / "Databases" / fileName).string();
    } catch (...) {
        DB_PATH = "Databases/" + fileName;  // fall back to the working directory
    }
}

// Parse a move token like "R", "R'" or "R2" into a MOVE, or nullopt if invalid.
static optional<RubiksCube::MOVE> parseMove(const string &token) {
    if (token.empty()) return nullopt;
    string t = token;
    transform(t.begin(), t.end(), t.begin(), ::toupper);
    if (t.size() > 2) return nullopt;
    char face = t[0];
    bool prime = t.size() == 2 && t[1] == '\'';
    bool two = t.size() == 2 && t[1] == '2';
    if (t.size() == 2 && !prime && !two) return nullopt;

    int base;
    switch (face) {
        case 'L': base = 0; break;
        case 'R': base = 3; break;
        case 'U': base = 6; break;
        case 'D': base = 9; break;
        case 'F': base = 12; break;
        case 'B': base = 15; break;
        default: return nullopt;
    }
    return static_cast<RubiksCube::MOVE>(base + (prime ? 1 : two ? 2 : 0));
}

// Build the corner pattern database (BFS to depth 8) and store it on disk.
static void buildDatabase(const string &path) {
    cout << "Building corner pattern database (one-time, may take a moment)...\n";
    error_code ec;
    filesystem::create_directories(filesystem::path(path).parent_path(), ec);
    if (ec) {
        cout << "Warning: could not create " << filesystem::path(path).parent_path().string()
             << " (" << ec.message() << ")\n";
    }
    CornerDBMaker maker(path, 0x99);
    maker.bfsAndStore();
    cout << "Database written to " << path << "\n";
}

static void printSolution(const vector<RubiksCube::MOVE> &moves) {
    cout << "Solution (" << moves.size() << " moves): ";
    for (auto m : moves) cout << RubiksCube::getMove(m) << " ";
    cout << "\n";
}

int main(int argc, char *argv[]) {
    resolveDbPath(argc, argv);
    RubiksCubeBitboard cube;
    int scrambleDepth = 0;  // moves applied since the cube was solved

    cout << "===========================================\n";
    cout << "        RUBIK'S CUBE SOLVER (C++)\n";
    cout << "===========================================\n";

    while (true) {
        cout << "\n----------------- Menu ------------------\n"
             << " 1. Print cube\n"
             << " 2. Apply moves (e.g. \"R U R' U2 F\")\n"
             << " 3. Random shuffle\n"
             << " 4. Solve with DFS      (light scrambles only)\n"
             << " 5. Solve with BFS      (light scrambles only)\n"
             << " 6. Solve with IDDFS    (light scrambles only)\n"
             << " 7. Solve with IDA*     (uses corner pattern DB)\n"
             << " 8. Reset cube to solved\n"
             << " 0. Exit\n"
             << "Choose: ";

        int choice;
        if (!(cin >> choice)) break;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 0) break;

        switch (choice) {
            case 1:
                cube.print();
                break;

            case 2: {
                cout << "Moves: ";
                string line;
                getline(cin, line);
                istringstream iss(line);
                string token;
                int applied = 0;
                while (iss >> token) {
                    auto move = parseMove(token);
                    if (!move) {
                        cout << "Invalid move: " << token << "\n";
                        break;
                    }
                    cube.move(*move);
                    applied++;
                }
                scrambleDepth += applied;
                cout << "Applied " << applied << " move(s).\n";
                break;
            }

            case 3: {
                unsigned n;
                cout << "Number of random moves: ";
                if (!(cin >> n)) break;
                auto shuffle = cube.randomShuffleCube(n);
                scrambleDepth = n;  // exact count of applied moves
                cout << "Shuffled with: ";
                for (auto m : shuffle) cout << RubiksCube::getMove(m) << " ";
                cout << "\n";
                break;
            }

            case 4: {
                int depth = min(scrambleDepth, 7);
                cout << "DFS search depth " << depth
                     << " (DFS is exponential — use IDA* for real scrambles)\n";
                DFSSolver<RubiksCubeBitboard, HashBitboard> solver(cube, depth);
                auto moves = solver.solve();
                if (!solver.rubiksCube.isSolved()) {
                    cout << "No solution within depth " << depth << ".\n";
                } else {
                    cube = solver.rubiksCube;
                    scrambleDepth = 0;
                    printSolution(moves);
                }
                break;
            }

            case 5: {
                if (scrambleDepth > 7) {
                    cout << "BFS needs exponential memory; use IDA* for scrambles over 7 moves.\n";
                    break;
                }
                BFSSolver<RubiksCubeBitboard, HashBitboard> solver(cube);
                auto moves = solver.solve();
                cube = solver.rubiksCube;
                scrambleDepth = 0;
                printSolution(moves);
                break;
            }

            case 6: {
                int depth = min(scrambleDepth, 7);
                cout << "IDDFS search depth " << depth << "\n";
                IDDFSSolver<RubiksCubeBitboard, HashBitboard> solver(cube, depth);
                auto moves = solver.solve();
                if (!solver.rubiksCube.isSolved()) {
                    cout << "No solution within depth " << depth << ".\n";
                } else {
                    cube = solver.rubiksCube;
                    scrambleDepth = 0;
                    printSolution(moves);
                }
                break;
            }

            case 7: {
                try {
                    IDAstarSolver<RubiksCubeBitboard, HashBitboard> solver(cube, DB_PATH);
                    auto moves = solver.solve();
                    cube = solver.rubiksCube;
                    scrambleDepth = 0;
                    printSolution(moves);
                } catch (const exception &e) {
                    cout << "Error: " << e.what() << "\n";
                    cout << "(If the path above looks wrong, run the program from a "
                            "fresh terminal tab inside the project folder.)\n";
                    cout << "Build it now? (y/n): ";
                    string ans;
                    getline(cin, ans);
                    if (ans == "y" || ans == "Y") buildDatabase(DB_PATH);
                }
                break;
            }

            case 8:
                cube = RubiksCubeBitboard();
                scrambleDepth = 0;
                cout << "Cube reset.\n";
                break;

            default:
                cout << "Unknown option.\n";
        }
    }

    cout << "Bye!\n";
    return 0;
}
