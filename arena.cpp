// Chuong trinh dau NegaMax (depth 4) voi IDQS, khong dung do hoa.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include "ChessAI.h"
#include "ChessModel.h"
using Clock = std::chrono::steady_clock;
static std::string key(const GameState& g) {
    std::string s;
    for (auto& r : g.board) for (auto& c : r) s += c;
    s += g.white_to_move ? 'w' : 'b';
    return s;
}
int main(int argc, char** argv) {
    // argv: negamax_is_white(1/0) think_ms max_plies game_id
    bool nega_white = std::atoi(argv[1]) != 0;
    int think = std::atoi(argv[2]);
    int max_plies = std::atoi(argv[3]);
    GameState g;
    ChessAI::resetPositionHistory();
    std::vector<Move> valid = g.getValidMoves();
    std::map<std::string, int> seen; seen[key(g)] = 1;
    std::string result = "cap"; int plies = 0;
    double nega_ms = 0, idqs_ms = 0; int nega_n = 0, idqs_n = 0;
    while (true) {
        if (g.checkmate) { result = g.white_to_move ? "black_mates" : "white_mates"; break; }
        if (g.stalemate || valid.empty()) { result = "stalemate"; break; }
        if (plies >= max_plies) { result = "cap"; break; }
        bool nega_turn = (g.white_to_move == nega_white);
        Move out = valid[0]; bool found = false; std::atomic<bool> done(false);
        auto t0 = Clock::now();
        if (nega_turn) ChessAI::findBestMove(g, valid, &out, &found, &done);
        else ChessAI::findBestMoveIterativeDeepening(g, valid, &out, &found, &done, think);
        double ms = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
        if (nega_turn) { nega_ms += ms; nega_n++; } else { idqs_ms += ms; idqs_n++; }
        Move chosen = found ? out : ChessAI::findRandomMove(valid);
        g.makeMove(chosen); plies++;
        valid = g.getValidMoves();
        if (++seen[key(g)] >= 3) { result = "threefold"; break; }
    }
    const char* winner = "draw";
    if (result == "white_mates") winner = nega_white ? "negamax" : "idqs";
    if (result == "black_mates") winner = nega_white ? "idqs" : "negamax";
    std::printf("%d %d %s %s %d %.0f %.0f\n", nega_white?1:0, think, winner, result.c_str(), plies,
                nega_n ? nega_ms / nega_n : 0.0, idqs_n ? idqs_ms / idqs_n : 0.0);
    return 0;
}
