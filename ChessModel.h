// cơ chế từng quân cờ 
#pragma once

#include <array>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// quyền nhập thành
struct CastleRights {
    bool wks;
    bool bks;
    bool wqs;
    bool bqs;

    CastleRights(bool wks_, bool bks_, bool wqs_, bool bqs_)
        : wks(wks_), bks(bks_), wqs(wqs_), bqs(bqs_) {}
};

class Move {
public:
    static const std::map<char, int> ranks_to_rows;
    static const std::map<int, char> rows_to_ranks;
    static const std::map<char, int> files_to_cols;
    static const std::map<int, char> cols_to_files;

    int start_row, start_col;
    int end_row, end_col;
    std::string piece_moved;
    std::string piece_captured;
    bool is_pawn_promotion;
    bool is_enpassant_move;
    bool is_castle_move;
    bool is_capture;
    char promotion_piece;
    int moveID;

    Move(std::pair<int, int> start_square, std::pair<int, int> end_square,
         const std::vector<std::vector<std::string>>& board,
         bool is_enpassant_move_ = false, bool is_castle_move_ = false);

    bool operator==(const Move& other) const;

    // trả về ký hiệu nước đi theo chuẩn cờ vua
    std::string getChessNotation() const;
    std::string getRankFile(int row, int col) const;
    std::string toString() const;   // tương ứng __str__
};

class GameState {
public:
    std::vector<std::vector<std::string>> board;

    bool white_to_move;                 // trắng đi trước
    std::vector<Move> move_log;         // lưu các nước đi đã thực hiện
    std::pair<int, int> white_king_location; // vị trí 2 con vua
    std::pair<int, int> black_king_location;
    bool checkmate;                     // chiếu bí
    bool stalemate;                     // hòa cờ
    bool in_check;                      // đang bị chiếu tướng không?

    // mỗi pin/check là (row, col, dr, dc)
    std::vector<std::array<int, 4>> pins;   // các quân cờ bị ghim
    std::vector<std::array<int, 4>> checks; // các quân cờ đang chiếu tướng
    std::pair<int, int> enpassant_possible;
    std::vector<std::pair<int, int>> enpassant_possible_log;

    CastleRights current_castling_rights;
    std::vector<CastleRights> castle_rights_log;

    GameState();

    void makeMove(const Move& move);
    void undoMove();
    void updateCastleRights(const Move& move);

    std::vector<Move> getValidMoves();
    bool inCheck();
    bool squareUnderAttack(int row, int col);
    std::vector<Move> getAllPossibleMoves();

    // trả về (in_check, pins, checks)
    std::tuple<bool, std::vector<std::array<int, 4>>, std::vector<std::array<int, 4>>>
    checkForPinsAndChecks();

    void getPawnMoves(int row, int col, std::vector<Move>& moves);
    void getRookMoves(int row, int col, std::vector<Move>& moves);
    void getKnightMoves(int row, int col, std::vector<Move>& moves);
    void getBishopMoves(int row, int col, std::vector<Move>& moves);
    void getQueenMoves(int row, int col, std::vector<Move>& moves);
    void getKingMoves(int row, int col, std::vector<Move>& moves);

    void getCastleMoves(int row, int col, std::vector<Move>& moves);
    void getKingsideCastleMoves(int row, int col, std::vector<Move>& moves);
    void getQueensideCastleMoves(int row, int col, std::vector<Move>& moves);

private:
    // gọi hàm sinh nước đi tương ứng với ký tự quân cờ ('p','R','N','B','Q','K')
    void callMoveFunction(char piece, int row, int col, std::vector<Move>& moves);
};
