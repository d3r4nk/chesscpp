// ChessModel.cpp
#include "ChessModel.h"
#include <cstdlib>  
const std::map<char, int> Move::ranks_to_rows = {
    {'1', 7}, {'2', 6}, {'3', 5}, {'4', 4}, {'5', 3}, {'6', 2}, {'7', 1}, {'8', 0}};
const std::map<int, char> Move::rows_to_ranks = {
    {7, '1'}, {6, '2'}, {5, '3'}, {4, '4'}, {3, '5'}, {2, '6'}, {1, '7'}, {0, '8'}};
const std::map<char, int> Move::files_to_cols = {
    {'a', 0}, {'b', 1}, {'c', 2}, {'d', 3}, {'e', 4}, {'f', 5}, {'g', 6}, {'h', 7}};
const std::map<int, char> Move::cols_to_files = {
    {0, 'a'}, {1, 'b'}, {2, 'c'}, {3, 'd'}, {4, 'e'}, {5, 'f'}, {6, 'g'}, {7, 'h'}};
Move::Move(std::pair<int, int> start_square, std::pair<int, int> end_square,
           const std::vector<std::vector<std::string>>& board,
           bool is_enpassant_move_, bool is_castle_move_) {
    start_row = start_square.first;
    start_col = start_square.second;
    end_row = end_square.first;
    end_col = end_square.second;
    piece_moved = board[start_row][start_col];
    piece_captured = board[end_row][end_col];

    // thăng chức cho tốt
    is_pawn_promotion = (piece_moved == "wp" && end_row == 0) ||
                        (piece_moved == "bp" && end_row == 7);

    is_enpassant_move = is_enpassant_move_;
    if (is_enpassant_move) {
        piece_captured = (piece_moved == "bp") ? "wp" : "bp";
    }

    is_castle_move = is_castle_move_;

    is_capture = (piece_captured != "--");
    promotion_piece = 'Q';
    moveID = start_row * 1000 + start_col * 100 + end_row * 10 + end_col;
}

bool Move::operator==(const Move& other) const {
    return moveID == other.moveID;
}

std::string Move::getRankFile(int row, int col) const {
    std::string s;
    s += cols_to_files.at(col);
    s += rows_to_ranks.at(row);
    return s;
}

std::string Move::getChessNotation() const {
    if (is_pawn_promotion) {
        return getRankFile(end_row, end_col) + "=" + promotion_piece;
    }
    if (is_castle_move) {
        if (end_col == 1) return "0-0-0";
        return "0-0";
    }
    if (is_enpassant_move) {
        std::string start_file(1, getRankFile(start_row, start_col)[0]);
        return start_file + "x" + getRankFile(end_row, end_col) + " e.p.";
    }
    if (piece_captured != "--") {
        if (piece_moved[1] == 'p') {
            std::string start_file(1, getRankFile(start_row, start_col)[0]);
            return start_file + "x" + getRankFile(end_row, end_col);
        }
        return std::string(1, piece_moved[1]) + "x" + getRankFile(end_row, end_col);
    }
    if (piece_moved[1] == 'p') {
        return getRankFile(end_row, end_col);
    }
    return std::string(1, piece_moved[1]) + getRankFile(end_row, end_col);
}

std::string Move::toString() const {
    if (is_castle_move) {
        return (end_col == 6) ? "0-0" : "0-0-0";
    }

    std::string end_square = getRankFile(end_row, end_col);

    if (piece_moved[1] == 'p') {
        if (is_capture) {
            std::string notation = std::string(1, cols_to_files.at(start_col)) + "x" + end_square;
            if (is_pawn_promotion) notation += "=" + std::string(1, promotion_piece);
            return notation;
        }
        return is_pawn_promotion ? (end_square + "=" + promotion_piece) : end_square;
    }

    std::string move_string(1, piece_moved[1]);
    if (is_capture) move_string += "x";
    return move_string + end_square;
}
// trạng thái game 
GameState::GameState()
    : white_to_move(true),
      white_king_location(7, 4),
      black_king_location(0, 4),
      checkmate(false),
      stalemate(false),
      in_check(false),
      enpassant_possible(-1, -1),
      current_castling_rights(true, true, true, true) {
    board = { // vẽ bàn cờ
        {"bR", "bN", "bB", "bQ", "bK", "bB", "bN", "bR"},
        {"bp", "bp", "bp", "bp", "bp", "bp", "bp", "bp"},
        {"--", "--", "--", "--", "--", "--", "--", "--"},
        {"--", "--", "--", "--", "--", "--", "--", "--"},
        {"--", "--", "--", "--", "--", "--", "--", "--"},
        {"--", "--", "--", "--", "--", "--", "--", "--"},
        {"wp", "wp", "wp", "wp", "wp", "wp", "wp", "wp"},
        {"wR", "wN", "wB", "wQ", "wK", "wB", "wN", "wR"}};

    enpassant_possible_log.push_back(enpassant_possible);
    castle_rights_log.push_back(current_castling_rights);
}

void GameState::callMoveFunction(char piece, int row, int col, std::vector<Move>& moves) {
    switch (piece) {
        case 'p': getPawnMoves(row, col, moves); break;
        case 'R': getRookMoves(row, col, moves); break;
        case 'N': getKnightMoves(row, col, moves); break;
        case 'B': getBishopMoves(row, col, moves); break;
        case 'Q': getQueenMoves(row, col, moves); break;
        case 'K': getKingMoves(row, col, moves); break;
        default: break;
    }
}

void GameState::makeMove(const Move& move) {
    board[move.start_row][move.start_col] = "--";
    board[move.end_row][move.end_col] = move.piece_moved;
    move_log.push_back(move);
    white_to_move = !white_to_move;

    // cập nhật vị trí của vua
    if (move.piece_moved == "wK") {
        white_king_location = {move.end_row, move.end_col};
    } else if (move.piece_moved == "bK") {
        black_king_location = {move.end_row, move.end_col};
    }

    // thăng chức cho tốt
    if (move.is_pawn_promotion) {
        board[move.end_row][move.end_col] =
            std::string(1, move.piece_moved[0]) + move.promotion_piece;
    }

    if (move.is_enpassant_move) {
        board[move.start_row][move.end_col] = "--";
    }
    if (move.piece_moved[1] == 'p' && std::abs(move.start_row - move.end_row) == 2) {
        enpassant_possible = {(move.start_row + move.end_row) / 2, move.start_col};
    } else {
        enpassant_possible = {-1, -1};
    }

    if (move.is_castle_move) {
        if (move.end_col - move.start_col == 2) {  // kingside
            board[move.end_row][move.end_col - 1] = board[move.end_row][move.end_col + 1];
            board[move.end_row][move.end_col + 1] = "--";
        } else {  // queenside
            board[move.end_row][move.end_col + 1] = board[move.end_row][move.end_col - 2];
            board[move.end_row][move.end_col - 2] = "--";
        }
    }

    enpassant_possible_log.push_back(enpassant_possible);
    updateCastleRights(move);
    castle_rights_log.push_back(current_castling_rights);
}

void GameState::undoMove() {
    if (!move_log.empty()) {
        Move move = move_log.back();
        move_log.pop_back();
        board[move.start_row][move.start_col] = move.piece_moved;
        board[move.end_row][move.end_col] = move.piece_captured;
        white_to_move = !white_to_move;

        if (move.piece_moved == "wK") {
            white_king_location = {move.start_row, move.start_col};
        } else if (move.piece_moved == "bK") {
            black_king_location = {move.start_row, move.start_col};
        }

        if (move.is_enpassant_move) {
            board[move.end_row][move.end_col] = "--";
            board[move.start_row][move.end_col] = move.piece_captured;
        }

        enpassant_possible_log.pop_back();
        enpassant_possible = enpassant_possible_log.back();

        castle_rights_log.pop_back();
        current_castling_rights = castle_rights_log.back();

        if (move.is_castle_move) {
            if (move.end_col - move.start_col == 2) {
                board[move.end_row][move.end_col + 1] = board[move.end_row][move.end_col - 1];
                board[move.end_row][move.end_col - 1] = "--";
            } else {
                board[move.end_row][move.end_col - 2] = board[move.end_row][move.end_col + 1];
                board[move.end_row][move.end_col + 1] = "--";
            }
        }
        checkmate = false;
        stalemate = false;
    }
}

void GameState::updateCastleRights(const Move& move) {
    if (move.piece_captured == "wR") {
        if (move.end_col == 0) current_castling_rights.wqs = false;
        else if (move.end_col == 7) current_castling_rights.wks = false;
    } else if (move.piece_captured == "bR") {
        if (move.end_col == 0) current_castling_rights.bqs = false;
        else if (move.end_col == 7) current_castling_rights.bks = false;
    }

    if (move.piece_moved == "wK") {
        current_castling_rights.wqs = false;
        current_castling_rights.wks = false;
    } else if (move.piece_moved == "bK") {
        current_castling_rights.bqs = false;
        current_castling_rights.bks = false;
    } else if (move.piece_moved == "wR") {
        if (move.start_row == 7) {
            if (move.start_col == 0) current_castling_rights.wqs = false;
            else if (move.start_col == 7) current_castling_rights.wks = false;
        }
    } else if (move.piece_moved == "bR") {
        if (move.start_row == 0) {
            if (move.start_col == 0) current_castling_rights.bqs = false;
            else if (move.start_col == 7) current_castling_rights.bks = false;
        }
    }
}

std::vector<Move> GameState::getValidMoves() {
    CastleRights temp_castle_rights = current_castling_rights;

    std::vector<Move> moves;
    auto result = checkForPinsAndChecks();
    in_check = std::get<0>(result);
    pins = std::get<1>(result);
    checks = std::get<2>(result);

    int king_row, king_col;
    if (white_to_move) {
        king_row = white_king_location.first;
        king_col = white_king_location.second;
    } else {
        king_row = black_king_location.first;
        king_col = black_king_location.second;
    }

    if (in_check) {
        if (checks.size() == 1) {  // chỉ bị 1 quân chiếu
            moves = getAllPossibleMoves();

            std::array<int, 4> check = checks[0];
            int check_row = check[0];
            int check_col = check[1];
            std::string piece_checking = board[check_row][check_col];
            std::vector<std::pair<int, int>> valid_squares;

            if (piece_checking[1] == 'N') {
                valid_squares.push_back({check_row, check_col});
            } else {
                for (int i = 1; i < 8; ++i) {
                    std::pair<int, int> valid_square = {king_row + check[2] * i,
                                                         king_col + check[3] * i};
                    valid_squares.push_back(valid_square);
                    if (valid_square.first == check_row && valid_square.second == check_col) {
                        break;
                    }
                }
            }

            for (int i = static_cast<int>(moves.size()) - 1; i >= 0; --i) {
                if (moves[i].piece_moved[1] != 'K') {
                    std::pair<int, int> end_sq = {moves[i].end_row, moves[i].end_col};
                    bool found = false;
                    for (auto& vs : valid_squares) {
                        if (vs == end_sq) { found = true; break; }
                    }
                    if (!found) {
                        moves.erase(moves.begin() + i);
                    }
                }
            }
        } else {  // bị chiếu bởi nhiều hơn 1 quân -> vua phải di chuyển
            getKingMoves(king_row, king_col, moves);
        }
    } else {  // chưa bị chiếu
        moves = getAllPossibleMoves();
        if (white_to_move) {
            getCastleMoves(white_king_location.first, white_king_location.second, moves);
        } else {
            getCastleMoves(black_king_location.first, black_king_location.second, moves);
        }
    }

    if (moves.empty()) {
        if (inCheck()) {
            checkmate = true;
        } else {
            stalemate = true;
        }
    } else {
        checkmate = false;
        stalemate = false;
    }

    current_castling_rights = temp_castle_rights;
    return moves;
}

bool GameState::inCheck() {
    if (white_to_move) {
        return squareUnderAttack(white_king_location.first, white_king_location.second);
    }
    return squareUnderAttack(black_king_location.first, black_king_location.second);
}

bool GameState::squareUnderAttack(int row, int col) {
    white_to_move = !white_to_move;
    std::vector<Move> opponents_moves = getAllPossibleMoves();
    white_to_move = !white_to_move;
    for (auto& move : opponents_moves) {
        if (move.end_row == row && move.end_col == col) {
            return true;
        }
    }
    return false;
}

std::vector<Move> GameState::getAllPossibleMoves() {
    std::vector<Move> moves;
    for (int row = 0; row < static_cast<int>(board.size()); ++row) {
        for (int col = 0; col < static_cast<int>(board[row].size()); ++col) {
            char turn = board[row][col][0];
            if ((turn == 'w' && white_to_move) || (turn == 'b' && !white_to_move)) {
                char piece = board[row][col][1];
                callMoveFunction(piece, row, col, moves);
            }
        }
    }
    return moves;
}
// trả về (in_check, pins, checks)
std::tuple<bool, std::vector<std::array<int, 4>>, std::vector<std::array<int, 4>>>
GameState::checkForPinsAndChecks() {
    std::vector<std::array<int, 4>> local_pins;
    std::vector<std::array<int, 4>> local_checks;
    bool local_in_check = false;

    char enemy_color, ally_color;
    int start_row, start_col;
    if (white_to_move) {
        enemy_color = 'b';
        ally_color = 'w';
        start_row = white_king_location.first;
        start_col = white_king_location.second;
    } else {
        enemy_color = 'w';
        ally_color = 'b';
        start_row = black_king_location.first;
        start_col = black_king_location.second;
    }

    static const int directions[8][2] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1},
                                          {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
    for (int j = 0; j < 8; ++j) {
        int dr = directions[j][0];
        int dc = directions[j][1];
        bool has_possible_pin = false;
        std::array<int, 4> possible_pin{};

        for (int i = 1; i < 8; ++i) {
            int end_row = start_row + dr * i;
            int end_col = start_col + dc * i;
            if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
                std::string end_piece = board[end_row][end_col];
                if (end_piece[0] == ally_color && end_piece[1] != 'K') {
                    if (!has_possible_pin) {
                        possible_pin = {end_row, end_col, dr, dc};
                        has_possible_pin = true;
                    } else {
                        break;
                    }
                } else if (end_piece[0] == enemy_color) {
                    char enemy_type = end_piece[1];
                    bool is_check =
                        (0 <= j && j <= 3 && enemy_type == 'R') ||
                        (4 <= j && j <= 7 && enemy_type == 'B') ||
                        (i == 1 && enemy_type == 'p' &&
                         ((enemy_color == 'w' && 6 <= j && j <= 7) ||
                          (enemy_color == 'b' && 4 <= j && j <= 5))) ||
                        (enemy_type == 'Q') ||
                        (i == 1 && enemy_type == 'K');

                    if (is_check) {
                        if (!has_possible_pin) {
                            local_in_check = true;
                            local_checks.push_back({end_row, end_col, dr, dc});
                            break;
                        } else {
                            local_pins.push_back(possible_pin);
                            break;
                        }
                    } else {
                        break;
                    }
                }
            } else {
                break;
            }
        }
    }

    static const int knight_moves[8][2] = {{-2, -1}, {-2, 1}, {-1, 2}, {1, 2},
                                            {2, -1}, {2, 1}, {-1, -2}, {1, -2}};
    for (auto& km : knight_moves) {
        int end_row = start_row + km[0];
        int end_col = start_col + km[1];
        if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
            std::string end_piece = board[end_row][end_col];
            if (end_piece[0] == enemy_color && end_piece[1] == 'N') {
                local_in_check = true;
                local_checks.push_back({end_row, end_col, km[0], km[1]});
            }
        }
    }

    return {local_in_check, local_pins, local_checks};
}
// nước đi của quân tốt
void GameState::getPawnMoves(int row, int col, std::vector<Move>& moves) {
    bool piece_pinned = false;
    std::pair<int, int> pin_direction = {0, 0};

    for (int i = static_cast<int>(pins.size()) - 1; i >= 0; --i) {
        if (pins[i][0] == row && pins[i][1] == col) {
            piece_pinned = true;
            pin_direction = {pins[i][2], pins[i][3]};
            pins.erase(pins.begin() + i);
            break;
        }
    }

    int move_amount, start_row_val;
    char enemy_color;
    int king_row, king_col;
    if (white_to_move) {
        move_amount = -1;
        start_row_val = 6;
        enemy_color = 'b';
        king_row = white_king_location.first;
        king_col = white_king_location.second;
    } else {
        move_amount = 1;
        start_row_val = 1;
        enemy_color = 'w';
        king_row = black_king_location.first;
        king_col = black_king_location.second;
    }

    if (board[row + move_amount][col] == "--") {
        if (!piece_pinned || pin_direction == std::make_pair(move_amount, 0)) {
            moves.push_back(Move({row, col}, {row + move_amount, col}, board));
            if (row == start_row_val && board[row + 2 * move_amount][col] == "--") {
                moves.push_back(Move({row, col}, {row + 2 * move_amount, col}, board));
            }
        }
    }

    if (col - 1 >= 0) {
        if (!piece_pinned || pin_direction == std::make_pair(move_amount, -1)) {
            if (board[row + move_amount][col - 1][0] == enemy_color) {
                moves.push_back(Move({row, col}, {row + move_amount, col - 1}, board));
            }
            if (std::make_pair(row + move_amount, col - 1) == enpassant_possible) {
                bool attacking_piece = false, blocking_piece = false;
                if (king_row == row) {
                    std::vector<int> inside_range, outside_range;
                    if (king_col < col) {
                        for (int i = king_col + 1; i < col - 1; ++i) inside_range.push_back(i);
                        for (int i = col + 1; i < 8; ++i) outside_range.push_back(i);
                    } else {
                        for (int i = king_col - 1; i > col; --i) inside_range.push_back(i);
                        for (int i = col - 2; i >= 0; --i) outside_range.push_back(i);
                    }
                    // kiểm tra sau khi bắt tốt qua đường thì có quân nào chiếu vào vua không ? 
                    // nếu có thì nước đi đó bị cấm
                    for (int i : inside_range) {
                        if (board[row][i] != "--") blocking_piece = true;
                    }
                    for (int i : outside_range) {
                        std::string square = board[row][i];
                        if (square[0] == enemy_color && (square[1] == 'R' || square[1] == 'Q')) {
                            attacking_piece = true;
                        } else if (square != "--") {
                            blocking_piece = true;
                        }
                    }
                }
                if (!attacking_piece || blocking_piece) {
                    moves.push_back(Move({row, col}, {row + move_amount, col - 1}, board, true));
                }
            }
        }
    }

    if (col + 1 <= 7) {
        if (!piece_pinned || pin_direction == std::make_pair(move_amount, 1)) {
            if (board[row + move_amount][col + 1][0] == enemy_color) {
                moves.push_back(Move({row, col}, {row + move_amount, col + 1}, board));
            }
            if (std::make_pair(row + move_amount, col + 1) == enpassant_possible) {
                bool attacking_piece = false, blocking_piece = false;
                if (king_row == row) {
                    std::vector<int> inside_range, outside_range;
                    if (king_col < col) {
                        for (int i = king_col + 1; i < col; ++i) inside_range.push_back(i);
                        for (int i = col + 2; i < 8; ++i) outside_range.push_back(i);
                    } else {
                        for (int i = king_col - 1; i > col + 1; --i) inside_range.push_back(i);
                        for (int i = col - 1; i >= 0; --i) outside_range.push_back(i);
                    }
                    for (int i : inside_range) {
                        if (board[row][i] != "--") blocking_piece = true;
                    }
                    for (int i : outside_range) {
                        std::string square = board[row][i];
                        if (square[0] == enemy_color && (square[1] == 'R' || square[1] == 'Q')) {
                            attacking_piece = true;
                        } else if (square != "--") {
                            blocking_piece = true;
                        }
                    }
                }
                if (!attacking_piece || blocking_piece) {
                    moves.push_back(Move({row, col}, {row + move_amount, col + 1}, board, true));
                }
            }
        }
    }
}
// nước đi của quân xe
void GameState::getRookMoves(int row, int col, std::vector<Move>& moves) {
    bool piece_pinned = false;
    std::pair<int, int> pin_direction = {0, 0};

    for (int i = static_cast<int>(pins.size()) - 1; i >= 0; --i) {
        if (pins[i][0] == row && pins[i][1] == col) {
            piece_pinned = true;
            pin_direction = {pins[i][2], pins[i][3]};
            if (board[row][col][1] != 'Q') {
                pins.erase(pins.begin() + i);
            }
            break;
        }
    }

    static const int directions[4][2] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1}};
    char enemy_color = white_to_move ? 'b' : 'w';
    for (auto& d : directions) {
        for (int i = 1; i < 8; ++i) {
            int end_row = row + d[0] * i;
            int end_col = col + d[1] * i;
            if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
                if (!piece_pinned || pin_direction == std::make_pair(d[0], d[1]) ||
                    pin_direction == std::make_pair(-d[0], -d[1])) {
                    std::string end_piece = board[end_row][end_col];
                    if (end_piece == "--") {
                        moves.push_back(Move({row, col}, {end_row, end_col}, board));
                    } else if (end_piece[0] == enemy_color) {
                        moves.push_back(Move({row, col}, {end_row, end_col}, board));
                        break;
                    } else {
                        break;
                    }
                }
            } else {
                break;
            }
        }
    }
}
// nước đi của quân mã
void GameState::getKnightMoves(int row, int col, std::vector<Move>& moves) {
    bool piece_pinned = false;
    for (int i = static_cast<int>(pins.size()) - 1; i >= 0; --i) {
        if (pins[i][0] == row && pins[i][1] == col) {
            piece_pinned = true;
            pins.erase(pins.begin() + i);
            break;
        }
    }

    static const int knight_moves[8][2] = {{-2, -1}, {-2, 1}, {-1, 2}, {1, 2},
                                            {2, -1}, {2, 1}, {-1, -2}, {1, -2}};
    char ally_color = white_to_move ? 'w' : 'b';
    for (auto& m : knight_moves) {
        int end_row = row + m[0];
        int end_col = col + m[1];
        if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
            if (!piece_pinned) {
                std::string end_piece = board[end_row][end_col];
                if (end_piece[0] != ally_color) {
                    moves.push_back(Move({row, col}, {end_row, end_col}, board));
                }
            }
        }
    }
}
// nước đi của quân tượng
void GameState::getBishopMoves(int row, int col, std::vector<Move>& moves) {
    bool piece_pinned = false;
    std::pair<int, int> pin_direction = {0, 0};

    for (int i = static_cast<int>(pins.size()) - 1; i >= 0; --i) {
        if (pins[i][0] == row && pins[i][1] == col) {
            piece_pinned = true;
            pin_direction = {pins[i][2], pins[i][3]};
            pins.erase(pins.begin() + i);
            break;
        }
    }

    static const int directions[4][2] = {{-1, -1}, {-1, 1}, {1, 1}, {1, -1}};
    char enemy_color = white_to_move ? 'b' : 'w';
    for (auto& d : directions) {
        for (int i = 1; i < 8; ++i) {
            int end_row = row + d[0] * i;
            int end_col = col + d[1] * i;
            if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
                if (!piece_pinned || pin_direction == std::make_pair(d[0], d[1]) ||
                    pin_direction == std::make_pair(-d[0], -d[1])) {
                    std::string end_piece = board[end_row][end_col];
                    if (end_piece == "--") {
                        moves.push_back(Move({row, col}, {end_row, end_col}, board));
                    } else if (end_piece[0] == enemy_color) {
                        moves.push_back(Move({row, col}, {end_row, end_col}, board));
                        break;
                    } else {
                        break;
                    }
                }
            } else {
                break;
            }
        }
    }
}

void GameState::getQueenMoves(int row, int col, std::vector<Move>& moves) {
    // quân hậu kế thừa nước đi của tượng và xe
    getBishopMoves(row, col, moves);
    getRookMoves(row, col, moves);
}
// nước đi của vua và kiểm tra xem có bị chiếu tướng không
void GameState::getKingMoves(int row, int col, std::vector<Move>& moves) {
    static const int row_moves[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    static const int col_moves[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
    char ally_color = white_to_move ? 'w' : 'b';

    for (int i = 0; i < 8; ++i) {
        int end_row = row + row_moves[i];
        int end_col = col + col_moves[i];
        if (end_row >= 0 && end_row <= 7 && end_col >= 0 && end_col <= 7) {
            std::string end_piece = board[end_row][end_col];
            if (end_piece[0] != ally_color) {
                // kiểm tra có bị chiếu tướng không?
                if (ally_color == 'w') {
                    white_king_location = {end_row, end_col};
                } else {
                    black_king_location = {end_row, end_col};
                }
                auto result = checkForPinsAndChecks();
                bool local_in_check = std::get<0>(result);
                if (!local_in_check) {
                    moves.push_back(Move({row, col}, {end_row, end_col}, board));
                }
                // đặt vua trở lại vị trí ban đầu
                if (ally_color == 'w') {
                    white_king_location = {row, col};
                } else {
                    black_king_location = {row, col};
                }
            }
        }
    }
}
// nhập thành
void GameState::getCastleMoves(int row, int col, std::vector<Move>& moves) {
    if (squareUnderAttack(row, col)) {
        return;
    }
    if ((white_to_move && current_castling_rights.wks) ||
        (!white_to_move && current_castling_rights.bks)) {
        getKingsideCastleMoves(row, col, moves);
    }
    if ((white_to_move && current_castling_rights.wqs) ||
        (!white_to_move && current_castling_rights.bqs)) {
        getQueensideCastleMoves(row, col, moves);
    }
}
// nhập thành cánh vua
void GameState::getKingsideCastleMoves(int row, int col, std::vector<Move>& moves) {
    if (board[row][col + 1] == "--" && board[row][col + 2] == "--") {
        if (!squareUnderAttack(row, col + 1) && !squareUnderAttack(row, col + 2)) {
            moves.push_back(Move({row, col}, {row, col + 2}, board, false, true));
        }
    }
}
// nhập thành cánh hậu
void GameState::getQueensideCastleMoves(int row, int col, std::vector<Move>& moves) {
    if (board[row][col - 1] == "--" && board[row][col - 2] == "--" &&
        board[row][col - 3] == "--") {
        if (!squareUnderAttack(row, col - 1) && !squareUnderAttack(row, col - 2)) {
            moves.push_back(Move({row, col}, {row, col - 2}, board, false, true));
        }
    }
}
