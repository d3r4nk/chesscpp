// ChessAI.cpp
#include "ChessAI.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <random>
namespace ChessAI {
// Điểm số tính theo centipawn (1 tốt = 100) để không mất phần thập phân của bảng vị trí.
// CHECKMATE phải lớn hơn tổng vật chất rất nhiều; INF lớn hơn mọi điểm có thể có.
const int CHECKMATE = 100000;
const int STALEMATE = 0;
const int INF = CHECKMATE + 1;
const int DEPTH = 4;
const int ID_TIME_MS = 1500; 
const int ID_MAX_DEPTH = 12;
// Điểm chiếu hết có dạng CHECKMATE - ply; trên ngưỡng này nghĩa là "đã thấy chiếu hết"
const int MATE_THRESHOLD = CHECKMATE - 1000;

const std::map<char, int> piece_score = {
    {'K', 0}, {'Q', 9}, {'R', 5}, {'B', 3}, {'N', 3}, {'p', 1}};

namespace {

using Table = std::vector<std::vector<double>>;

Table reversedRows(const Table& t) {
    Table r(t.rbegin(), t.rend());
    return r;
}
// vị trí chiến lược của các quân cờ
const Table knight_scores = {
    {0.0, 0.1, 0.2, 0.2, 0.2, 0.2, 0.1, 0.0},
    {0.1, 0.3, 0.5, 0.5, 0.5, 0.5, 0.3, 0.1},
    {0.2, 0.5, 0.6, 0.65, 0.65, 0.6, 0.5, 0.2},
    {0.2, 0.55, 0.65, 0.7, 0.7, 0.65, 0.55, 0.2},
    {0.2, 0.5, 0.65, 0.7, 0.7, 0.65, 0.5, 0.2},
    {0.2, 0.55, 0.6, 0.65, 0.65, 0.6, 0.55, 0.2},
    {0.1, 0.3, 0.5, 0.55, 0.55, 0.5, 0.3, 0.1},
    {0.0, 0.1, 0.2, 0.2, 0.2, 0.2, 0.1, 0.0}};

const Table bishop_scores = {
    {0.0, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.0},
    {0.2, 0.4, 0.4, 0.4, 0.4, 0.4, 0.4, 0.2},
    {0.2, 0.4, 0.5, 0.6, 0.6, 0.5, 0.4, 0.2},
    {0.2, 0.5, 0.5, 0.6, 0.6, 0.5, 0.5, 0.2},
    {0.2, 0.4, 0.6, 0.6, 0.6, 0.6, 0.4, 0.2},
    {0.2, 0.6, 0.6, 0.6, 0.6, 0.6, 0.6, 0.2},
    {0.2, 0.5, 0.4, 0.4, 0.4, 0.4, 0.5, 0.2},
    {0.0, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.0}};

const Table rook_scores = {
    {0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25},
    {0.5, 0.75, 0.75, 0.75, 0.75, 0.75, 0.75, 0.5},
    {0.0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.0},
    {0.0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.0},
    {0.0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.0},
    {0.0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.0},
    {0.0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.0},
    {0.25, 0.25, 0.25, 0.5, 0.5, 0.25, 0.25, 0.25}};

const Table queen_scores = {
    {0.0, 0.2, 0.2, 0.3, 0.3, 0.2, 0.2, 0.0},
    {0.2, 0.4, 0.4, 0.4, 0.4, 0.4, 0.4, 0.2},
    {0.2, 0.4, 0.5, 0.5, 0.5, 0.5, 0.4, 0.2},
    {0.3, 0.4, 0.5, 0.5, 0.5, 0.5, 0.4, 0.3},
    {0.4, 0.4, 0.5, 0.5, 0.5, 0.5, 0.4, 0.3},
    {0.2, 0.5, 0.5, 0.5, 0.5, 0.5, 0.4, 0.2},
    {0.2, 0.4, 0.5, 0.4, 0.4, 0.4, 0.4, 0.2},
    {0.0, 0.2, 0.2, 0.3, 0.3, 0.2, 0.2, 0.0}};

const Table pawn_scores = {
    {0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8},
    {0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7},
    {0.3, 0.3, 0.4, 0.5, 0.5, 0.4, 0.3, 0.3},
    {0.25, 0.25, 0.3, 0.45, 0.45, 0.3, 0.25, 0.25},
    {0.2, 0.2, 0.2, 0.4, 0.4, 0.2, 0.2, 0.2},
    {0.25, 0.15, 0.1, 0.2, 0.2, 0.1, 0.15, 0.25},
    {0.25, 0.3, 0.3, 0.0, 0.0, 0.3, 0.3, 0.25},
    {0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2, 0.2}};

const std::map<std::string, Table> piece_position_scores = {
    {"wN", knight_scores}, {"bN", reversedRows(knight_scores)},  // đảo ngược lại cho quân đen
    {"wB", bishop_scores}, {"bB", reversedRows(bishop_scores)},
    {"wQ", queen_scores},  {"bQ", reversedRows(queen_scores)},
    {"wR", rook_scores},   {"bR", reversedRows(rook_scores)},
    {"wp", pawn_scores},   {"bp", reversedRows(pawn_scores)}};

// ---- Tham số đánh giá tàn cuộc (mop-up) ----
constexpr int MOPUP_MIN_LEAD = 200;          // bên hơn ít nhất 2 tốt mới bật mop-up
constexpr int MOPUP_MAX_ENEMY_MATERIAL = 3;  // đối phương chỉ còn tối đa 1 quân nhẹ (không tính tốt)
constexpr int MOPUP_EDGE_WEIGHT = 10;        // thưởng cho mỗi bậc đẩy vua địch ra rìa
constexpr int MOPUP_KING_WEIGHT = 4;         // thưởng cho mỗi bậc đưa vua mình lại gần

// khoảng cách tới 4 ô trung tâm: 0 (giữa bàn) .. 6 (góc)
inline int centerDist(int r, int c) {
    return std::max(3 - r, r - 4) + std::max(3 - c, c - 4);
}

}  

int scoreBoard(GameState& game_state) {
    if (game_state.checkmate) {
        return game_state.white_to_move ? -CHECKMATE : CHECKMATE;
    }
    if (game_state.stalemate) {
        return STALEMATE;
    }

    // Tính bằng số nguyên centipawn: không còn bị static_cast<int> cắt cụt phần thập phân
    int score = 0;
    int wk_r = -1, wk_c = -1, bk_r = -1, bk_c = -1;
    int w_material = 0, b_material = 0;  // vật chất không tính tốt và vua

    for (size_t row = 0; row < game_state.board.size(); ++row) {
        for (size_t col = 0; col < game_state.board[row].size(); ++col) {
            const std::string& piece = game_state.board[row][col];
            if (piece == "--") continue;

            const char color = piece[0];
            const char type = piece[1];

            int piece_position_score = 0;
            if (type != 'K') {
                auto it = piece_position_scores.find(piece);
                if (it != piece_position_scores.end()) {
                    piece_position_score =
                        static_cast<int>(std::lround(it->second[row][col] * 100.0));
                }
            }
            const int base_score = piece_score.at(type);
            const int value = base_score * 100 + piece_position_score;

            if (color == 'w') {
                score += value;
                if (type == 'K') {
                    wk_r = static_cast<int>(row);
                    wk_c = static_cast<int>(col);
                } else if (type != 'p') {
                    w_material += base_score;
                }
            } else if (color == 'b') {
                score -= value;
                if (type == 'K') {
                    bk_r = static_cast<int>(row);
                    bk_c = static_cast<int>(col);
                } else if (type != 'p') {
                    b_material += base_score;
                }
            }
        }
    }

    // Mop-up: bên đang hơn rõ rệt và đối phương gần như trơ trụi
    // -> thưởng khi vua đối phương bị đẩy ra rìa/góc và vua mình tiến lại gần,
    //    tạo "dốc" điểm số dẫn tới chiếu hết (K+Q vs K, K+R vs K, ...)
    if (wk_r >= 0 && bk_r >= 0) {
        const int king_dist = std::abs(wk_r - bk_r) + std::abs(wk_c - bk_c);  // 1..14
        if (score > MOPUP_MIN_LEAD && b_material <= MOPUP_MAX_ENEMY_MATERIAL) {
            score += MOPUP_EDGE_WEIGHT * centerDist(bk_r, bk_c) +
                     MOPUP_KING_WEIGHT * (14 - king_dist);
        } else if (score < -MOPUP_MIN_LEAD && w_material <= MOPUP_MAX_ENEMY_MATERIAL) {
            score -= MOPUP_EDGE_WEIGHT * centerDist(wk_r, wk_c) +
                     MOPUP_KING_WEIGHT * (14 - king_dist);
        }
    }
    return score;
}

namespace {
// Điểm theo góc nhìn bên đang đi (negamax), có tính khoảng cách chiếu hết.
// ply = số nước (nửa nước) kể từ gốc tìm kiếm. Bị chiếu hết càng muộn thì điểm càng đỡ tệ,
// nên bên thắng sẽ chọn đường chiếu hết NGẮN NHẤT thay vì đi lòng vòng.
int scoreForSide(GameState& game_state, int turn_multiplier, int ply) {
    if (game_state.checkmate) {
        return -(CHECKMATE - ply);  // bên đang đi bị chiếu hết
    }
    if (game_state.stalemate) {
        return STALEMATE;
    }
    return turn_multiplier * scoreBoard(game_state);
}
}  

Move findRandomMove(const std::vector<Move>& valid_moves) {
    static std::mt19937 rng(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<size_t> dist(0, valid_moves.size() - 1);
    return valid_moves[dist(rng)];
}
// NegaMax với cắt tỉa alpha-beta
int negaMaxWithPruning(GameState& game_state, std::vector<Move>& valid_moves, int depth,
                        int alpha, int beta, int turn_multiplier, Move* next_move_out,
                        bool* next_move_set) {
    const int ply = DEPTH - depth;  // giả định lệnh gọi gốc có depth == DEPTH
    if (depth == 0 || valid_moves.empty()) {
        return scoreForSide(game_state, turn_multiplier, ply);
    }

    int max_score = -INF;
    for (auto& move : valid_moves) {
        game_state.makeMove(move);
        std::vector<Move> next_moves = game_state.getValidMoves();
        int score = -negaMaxWithPruning(game_state, next_moves, depth - 1, -beta, -alpha,
                                         -turn_multiplier, next_move_out, next_move_set);
        if (score > max_score) {
            max_score = score;
            if (depth == DEPTH) {
                *next_move_out = move;
                *next_move_set = true;
            }
        }
        game_state.undoMove();  // hoàn tác để thử các nước đi khác
        if (max_score > alpha) {
            alpha = max_score;
        }
        if (alpha >= beta) {
            break;  // cắt tỉa
        }
    }
    return max_score;
}

void findBestMove(GameState game_state, std::vector<Move> valid_moves, Move* out_move,
                   bool* found_move, std::atomic<bool>* thread_done) {
    // next_move = None
    *found_move = false;

    static std::mt19937 rng(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    // xáo trộn các nước đi hợp lệ để tránh việc AI luôn chọn cùng một nước đi
    std::shuffle(valid_moves.begin(), valid_moves.end(), rng);
    if (!valid_moves.empty()) {
        Move placeholder = valid_moves[0];
        negaMaxWithPruning(game_state, valid_moves, DEPTH, -INF, INF,
                            game_state.white_to_move ? 1 : -1, &placeholder, found_move);
        if (*found_move) {
            *out_move = placeholder;
        }
    }
    // nếu next_move vẫn là None , ChessView sẽ dùng findRandomMove
    *thread_done = true;
}
// cũng là NegaMax nhưng lặp lại nhiều lần với độ sâu tăng dần theo giới hạn thời gian 
namespace {

// ---- Phát hiện lặp thế cờ ----
// Khóa thế cờ: băm bàn cờ + bên đi (FNV-1a). Chưa tính quyền nhập thành / en passant
// vì không có thông tin đó ở đây; sai khác này hiếm và chỉ làm AI "thận trọng" hơn.
uint64_t positionKey(const GameState& gs) {
    uint64_t h = 1469598103934665603ULL;
    const uint64_t prime = 1099511628211ULL;
    for (const auto& row : gs.board) {
        for (const auto& square : row) {
            for (char ch : square) {
                h ^= static_cast<unsigned char>(ch);
                h *= prime;
            }
            h ^= 0xFFu;  // ngăn cách các ô
            h *= prime;
        }
    }
    h ^= gs.white_to_move ? 0x9E3779B97F4A7C15ULL : 0x7F4A7C159E3779B9ULL;
    h *= prime;
    return h;
}

int countPieces(const GameState& gs) {
    int n = 0;
    for (const auto& row : gs.board)
        for (const auto& square : row)
            if (square != "--") ++n;
    return n;
}

// Lịch sử các thế cờ AI đã thấy trong ván (cả thế gốc lẫn thế sau nước AI chọn).
// Số quân thay đổi (có ăn quân) nghĩa là các thế trước đó không thể lặp lại -> xóa,
// đồng thời cũng tự động reset khi bắt đầu ván mới (số quân tăng lại 32).
std::mutex g_history_mutex;
std::vector<uint64_t> g_history;
int g_last_piece_count = -1;

// Ghi nhận thế cờ hiện tại và trả về bản sao lịch sử (thế hiện tại nằm cuối).
std::vector<uint64_t> recordPosition(const GameState& gs) {
    std::lock_guard<std::mutex> lock(g_history_mutex);
    const int pieces = countPieces(gs);
    if (pieces != g_last_piece_count) {
        g_history.clear();
        g_last_piece_count = pieces;
    }
    const uint64_t key = positionKey(gs);
    // AI vs AI: thế sau nước vừa chọn chính là thế gốc của lượt sau -> không ghi trùng
    if (g_history.empty() || g_history.back() != key) {
        g_history.push_back(key);
    }
    return g_history;
}

struct SearchContext {
    std::chrono::steady_clock::time_point deadline;
    bool time_up = false;
    int node_counter = 0;
    int root_depth = 0;            // độ sâu của vòng lặp hiện tại, dùng tính ply cho mate distance
    std::vector<uint64_t> path;    // lịch sử ván + đường đi đang xét trong cây tìm kiếm
};

bool isRepetition(const SearchContext& ctx, uint64_t key) {
    return std::find(ctx.path.begin(), ctx.path.end(), key) != ctx.path.end();
}

constexpr int NODES_PER_TIME_CHECK = 2048; // số node dò trước khi kiểm tra thời gian
constexpr int MAX_QUIESCENCE_PLY = 8;  // giới hạn quiescence không cho chạy vô hạn

bool timeUp(SearchContext& ctx) {
    if (ctx.time_up) return true;
    if (++ctx.node_counter >= NODES_PER_TIME_CHECK) {
        ctx.node_counter = 0;
        if (std::chrono::steady_clock::now() >= ctx.deadline) {
            ctx.time_up = true;
        }
    }
    return ctx.time_up;
}
//Ở những nước có ăn quân/phong hậu, nó dò thêm vài nước quiescence sau đó để không bị lật kèo
int quiescence(GameState& game_state, std::vector<Move>& current_moves, int alpha, int beta,
               int turn_multiplier, SearchContext& ctx, int qply) {
    if (timeUp(ctx)) return 0;

    // ply của node này = root_depth (đã hết depth) + qply
    int stand_pat = scoreForSide(game_state, turn_multiplier, ctx.root_depth + qply);
    if (game_state.checkmate || game_state.stalemate) {
        return stand_pat;  
    }
    if (stand_pat >= beta) {
        return beta;  // cắt tỉa alpha-beta
    }
    if (stand_pat > alpha) {
        alpha = stand_pat;
    }
    if (qply >= MAX_QUIESCENCE_PLY) {
        return alpha;  
    }

    bool in_check = game_state.in_check;
    for (auto& move : current_moves) {
        bool is_noisy = move.is_capture || move.is_pawn_promotion;
        if (!in_check && !is_noisy) {
            continue;  
        }

        game_state.makeMove(move);
        std::vector<Move> next_moves = game_state.getValidMoves();
        int score = -quiescence(game_state, next_moves, -beta, -alpha, -turn_multiplier, ctx,
                                 qply + 1);
        game_state.undoMove();

        if (ctx.time_up) return 0;
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

// NegaMax + cắt tỉa alpha-beta, ghi nước đi tốt nhất vào *root_move khi
// depth == root_depth (tức là đang ở node gốc của lượt gọi này).
int negaMaxAlphaBeta(GameState& game_state, std::vector<Move>& valid_moves, int depth,
                      int root_depth, int alpha, int beta, int turn_multiplier,
                      SearchContext& ctx, Move* root_move, bool* root_move_set) {
    if (timeUp(ctx)) return 0;

    if (depth == 0) {
        return quiescence(game_state, valid_moves, alpha, beta, turn_multiplier, ctx, 0);
    }
    if (valid_moves.empty()) {
        // hết nước đi -> game_state.checkmate/stalemate đã được set bởi
        // getValidMoves() ở lệnh gọi trước đó; chiếu hết có tính khoảng cách (ply)
        return scoreForSide(game_state, turn_multiplier, root_depth - depth);
    }

    int max_score = -INF;
    for (auto& move : valid_moves) {
        game_state.makeMove(move);

        int score;
        const uint64_t key = positionKey(game_state);
        if (isRepetition(ctx, key)) {
            // thế cờ đã xuất hiện -> coi là hòa: bên đang hơn sẽ tránh, bên đang thua sẽ tìm
            score = STALEMATE;
        } else {
            ctx.path.push_back(key);
            std::vector<Move> next_moves = game_state.getValidMoves();
            score = -negaMaxAlphaBeta(game_state, next_moves, depth - 1, root_depth, -beta,
                                       -alpha, -turn_multiplier, ctx, root_move, root_move_set);
            ctx.path.pop_back();
        }
        game_state.undoMove();

        if (ctx.time_up) return 0;

        if (score > max_score) {
            max_score = score;
            if (depth == root_depth) {
                *root_move = move;
                *root_move_set = true;
            }
        }
        if (max_score > alpha) {
            alpha = max_score;
        }
        if (alpha >= beta) {
            break;  // cắt tỉa
        }
    }
    return max_score;
}

}  

// Gọi khi bắt đầu ván mới nếu muốn xóa lịch sử lặp thế cờ một cách tường minh
// (khai báo thêm trong ChessAI.h nếu cần). Bình thường không cần vì AI tự reset khi số quân đổi.
void resetPositionHistory() {
    std::lock_guard<std::mutex> lock(g_history_mutex);
    g_history.clear();
    g_last_piece_count = -1;
}

void findBestMoveIterativeDeepening(GameState game_state, std::vector<Move> valid_moves,
                                     Move* out_move, bool* found_move,
                                     std::atomic<bool>* thread_done, int think_time_ms) {
    *found_move = false;
    if (valid_moves.empty()) {
        *thread_done = true;
        return;
    }
    static std::mt19937 rng(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
// xáo trộn để tránh việc AI luôn chọn cùng một nước khi có nhiều lựa chọn ngang điểm
    std::shuffle(valid_moves.begin(), valid_moves.end(), rng);
    const int turn_multiplier = game_state.white_to_move ? 1 : -1;
    const auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(std::max(1, think_time_ms));

    // lịch sử các thế cờ đã qua (thế gốc nằm cuối) để phát hiện lặp
    const std::vector<uint64_t> base_path = recordPosition(game_state);

    Move best_so_far = valid_moves[0];
    bool have_best = false;
    for (int depth = 1; depth <= ID_MAX_DEPTH; ++depth) {
// ưu tiên xét lại nước tốt nhất của độ sâu trước lên đầu danh sách: giúp alpha-beta cắt tỉa hiệu quả hơn ở những độ sâu tiếp theo
        if (have_best) {
            auto it = std::find(valid_moves.begin(), valid_moves.end(), best_so_far);
            if (it != valid_moves.end() && it != valid_moves.begin()) {
                std::iter_swap(valid_moves.begin(), it);
            }
        }

        SearchContext ctx;
        ctx.deadline = deadline;
        ctx.root_depth = depth;
        ctx.path = base_path;

        Move depth_best = best_so_far;
        bool depth_best_set = false;
        std::vector<Move> moves_copy = valid_moves;

        const int root_score =
            negaMaxAlphaBeta(game_state, moves_copy, depth, depth, -INF, INF,
                              turn_multiplier, ctx, &depth_best, &depth_best_set);

        if (ctx.time_up) {
            break;  // hết giờ giữa chừng thì bỏ kết quả dở dang, giữ độ sâu trước
        }
        if (depth_best_set) {
            best_so_far = depth_best;
            have_best = true;
        }
        if (root_score >= MATE_THRESHOLD) {
            break;  // đã thấy đường chiếu hết thắng (ngắn nhất ở độ sâu này) -> đi luôn
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            break;
        }
    }

    if (have_best) {
        *out_move = best_so_far;
        *found_move = true;
        // ghi nhận thế cờ sau nước đã chọn để lượt sau còn biết đường tránh lặp
        game_state.makeMove(best_so_far);
        recordPosition(game_state);
        game_state.undoMove();
    }
    *thread_done = true;
}
}