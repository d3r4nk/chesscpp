// AI của cờ vua
#pragma once
#include <atomic>
#include <map>
#include <vector>
#include "ChessModel.h"
namespace ChessAI {
extern const int CHECKMATE;
extern const int STALEMATE;
extern const int DEPTH;
extern const std::map<char, int> piece_score;

// thời gian tối đa (ms) cho mỗi lần Iterative Deepening tính nước đi
// (dùng chung ngân sách thời gian với NegaMax gốc để 2 AI cân bằng nhau)
extern const int ID_TIME_MS;

// độ sâu tối đa mà Iterative Deepening được phép đạt tới (an toàn, tránh
// chạy vô hạn ở tàn cuộc khi bàn cờ còn ít quân và tìm kiếm rất nhanh)
extern const int ID_MAX_DEPTH;

// Tìm nước đi tốt nhất bằng NegaMax + cắt tỉa alpha-beta.
void findBestMove(GameState game_state, std::vector<Move> valid_moves,
                   Move* out_move, bool* found_move, std::atomic<bool>* thread_done);

int negaMaxWithPruning(GameState& game_state, std::vector<Move>& valid_moves, int depth,
                        int alpha, int beta, int turn_multiplier, Move* next_move_out,
                        bool* next_move_set);

int scoreBoard(GameState& game_state);

// nước đi ngẫu nhiên (fallback khi AI không tìm được nước đi)
Move findRandomMove(const std::vector<Move>& valid_moves);

// Tìm nước đi bằng Alpha-Beta + Iterative Deepening + Quiescence Search
// (chỉ dùng cho chế độ AI vs AI, đối đầu với NegaMax ở trên).
void findBestMoveIterativeDeepening(GameState game_state, std::vector<Move> valid_moves,
                                     Move* out_move, bool* found_move,
                                     std::atomic<bool>* thread_done,
                                     int think_time_ms = ID_TIME_MS);

void resetPositionHistory();

}  
