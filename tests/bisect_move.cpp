// Bisect which move causes the three cube models to disagree.
#include "../bits-stdc++.h"
#include "../Model/RubiksCube3dArray.cpp"
#include "../Model/RubiksCube1dArray.cpp"
#include "../Model/RubiksCubeBitboard.cpp"

using namespace std;

static bool statesEqual(const RubiksCube3dArray &a, const RubiksCube1dArray &b, const RubiksCubeBitboard &c) {
    for (int f = 0; f < 6; f++)
        for (int r = 0; r < 3; r++)
            for (int col = 0; col < 3; col++) {
                auto face = static_cast<RubiksCube::FACE>(f);
                if (a.getColor(face, r, col) != b.getColor(face, r, col)) return false;
                if (a.getColor(face, r, col) != c.getColor(face, r, col)) return false;
            }
    return true;
}

int main() {
    // Apply a random sequence move by move; report the FIRST move where models diverge.
    srand(42);
    for (int trial = 0; trial < 200; trial++) {
        RubiksCube3dArray c3;
        RubiksCube1dArray c1;
        RubiksCubeBitboard cb;
        int len = rand() % 60 + 5;
        for (int i = 0; i < len; i++) {
            auto move = static_cast<RubiksCube::MOVE>(rand() % 18);
            c3.move(move);
            c1.move(move);
            cb.move(move);
            if (!statesEqual(c3, c1, cb)) {
                cout << "FIRST divergence at step " << i << ", move " << RubiksCube::getMove(move)
                     << " (trial " << trial << ")\n";
                for (int f = 0; f < 6; f++)
                    for (int r = 0; r < 3; r++)
                        for (int col = 0; col < 3; col++) {
                            auto face = static_cast<RubiksCube::FACE>(f);
                            auto a = c3.getColor(face, r, col);
                            auto b = c1.getColor(face, r, col);
                            auto cc = cb.getColor(face, r, col);
                            if (!(a == b && a == cc)) {
                                cout << "  face " << f << " cell(" << r << "," << col << "): 3d="
                                     << (char) ('0' + (int) a) << " 1d=" << (char) ('0' + (int) b)
                                     << " bb=" << (char) ('0' + (int) cc) << "\n";
                            }
                        }
                // print both states for manual comparison
                cout << "--- 3d model ---\n";
                c3.print();
                cout << "--- bitboard model ---\n";
                cb.print();
                return 1;
            }
        }
    }
    cout << "No divergence found in 200 random sequences.\n";
    return 0;
}
