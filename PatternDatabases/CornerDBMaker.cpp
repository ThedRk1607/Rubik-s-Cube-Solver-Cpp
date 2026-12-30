#include "CornerDBMaker.h"

using namespace std;

// The single-argument constructor must use 0x99 (i.e. "at least 9" per nibble)
// so that unknown entries keep the heuristic admissible for IDA*.
CornerDBMaker::CornerDBMaker(string _fileName) : CornerDBMaker(_fileName, 0x99) {}

CornerDBMaker::CornerDBMaker(string _fileName, uint8_t init_val) {
    fileName = _fileName;
    cornerDB = CornerPatternDatabase(init_val);
}

// BFS over the corner-state graph up to max_depth moves and persist the DB.
bool CornerDBMaker::bfsAndStore(int max_depth) {
    RubiksCubeBitboard cube;
    queue<RubiksCubeBitboard> q;
    q.push(cube);
    cornerDB.setNumMoves(cube, 0);
    int curr_depth = 0;
    while (!q.empty()) {
        int n = q.size();
        curr_depth++;
        if (curr_depth > max_depth) break;
        for (int counter = 0; counter < n; counter++) {
            RubiksCubeBitboard node = q.front();
            q.pop();
            for (int i = 0; i < 18; i++) {
                auto curr_move = RubiksCube::MOVE(i);
                node.move(curr_move);
                if ((int) cornerDB.getNumMoves(node) > curr_depth) {
                    cornerDB.setNumMoves(node, curr_depth);
                    q.push(node);
                }
                node.invert(curr_move);
            }
        }
    }

    cornerDB.toFile(fileName);
    return true;
}
