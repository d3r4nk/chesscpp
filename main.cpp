// main.cpp
// Dùng SFML 3 để tạo giao diện đồ họa
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#endif
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include "ChessAI.h"
#include "ChessModel.h"

// global constants
static const unsigned int BOARD_WIDTH = 512;
static const unsigned int BOARD_HEIGHT = 512;
static const unsigned int MOVE_LOG_PANEL_WIDTH = 250;
static const unsigned int MOVE_LOG_PANEL_HEIGHT = BOARD_HEIGHT;
static const int DIMENSION = 8;
static const int SQUARE_SIZE = BOARD_HEIGHT / DIMENSION;
static const int MAX_FPS = 15;

static std::map<std::string, sf::Texture> IMAGES;
static sf::Color colors[2];  

struct GameSettings {
    bool human_white = true;
    bool dark_theme = false;
    bool flipped = false;
    bool sound_enabled = true;
    int think_time_ms = 1500;
    float animation_scale = 1.f;
};

static GameSettings settings;

static sf::Vector2f mapWindowPosition(const sf::RenderWindow& window,
                                     sf::Vector2i pixel_position) {
    return window.mapPixelToCoords(pixel_position);
}

// lịch sử trận đấu được lưu trong file match_history.txt, mỗi dòng có dạng: mode|timestamp|result
static const char* HISTORY_FILE_PATH = "match_history.txt";

struct MatchRecord {
    std::string mode;       // "singleplayer" | "multiplayer" | "aivsai"
    std::string timestamp;  // "YYYY-MM-DD HH:MM"
    std::string result;     // mô tả kết quả, ví dụ "White wins", "NegaMax wins", "Draw"
};

static std::string currentTimestamp() {
    std::time_t raw_time = std::time(nullptr);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &raw_time);
#else
    localtime_r(&raw_time, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M");
    return oss.str();
}

// ghi thêm một kết quả trận đấu vào file lịch sử
static void appendMatchRecord(const std::string& mode, const std::string& result) {
    std::ofstream out(HISTORY_FILE_PATH, std::ios::app);
    if (!out.is_open()) return;
    out << mode << "|" << currentTimestamp() << "|" << result << "\n";
}

// đọc toàn bộ lịch sử trận đấu từ file
static std::vector<MatchRecord> loadMatchHistory() {
    std::vector<MatchRecord> records;
    std::ifstream in(HISTORY_FILE_PATH);
    if (!in.is_open()) return records;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string field;
        while (std::getline(ss, field, '|')) {
            parts.push_back(field);
        }
        if (parts.size() == 3) {
            records.push_back(MatchRecord{parts[0], parts[1], parts[2]});
        }
    }
    return records;
}
// nạp hình ảnh quân cờ
static void loadImages() {
    static const std::vector<std::string> pieces = {"wp", "wR", "wN", "wB", "wK", "wQ",
                                                      "bp", "bR", "bN", "bB", "bK", "bQ"};
    for (const auto& piece : pieces) {
        sf::Texture tex;
        if (!tex.loadFromFile("images/" + piece + ".png")) {
            fprintf(stderr, "Khong the tai anh: images/%s.png\n", piece.c_str());
        }
        tex.setSmooth(true);
        IMAGES[piece] = std::move(tex);
    }
}

// nạp font chữ dùng cho menu / move log / end game text 
static bool loadAnyFont(sf::Font& font) {
    static const std::vector<std::string> candidates = {
        "arial.ttf",
        "fonts/arial.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/ARIALUNI.TTF",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/Library/Fonts/Arial.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"};
    for (const auto& path : candidates) {
        if (font.openFromFile(path)) return true;
    }
    return false;
}

// khai báo trước, dùng khi người dùng bấm vào "Match History" trong menu
static void showMatchHistory(sf::RenderWindow& window, sf::Font& font);
static void showSettings(sf::RenderWindow& window, sf::Font& font);

// menu chọn chế độ chơi
static std::string showMenu(sf::RenderWindow& window, sf::Font& font) {
    sf::Texture menu_texture;
    bool has_menu_image = menu_texture.loadFromFile("images/menu.png");
    std::optional<sf::Sprite> menu_sprite;
    if (has_menu_image) {
        menu_sprite.emplace(menu_texture);
        sf::Vector2u tsz = menu_texture.getSize();
        menu_sprite->setScale(sf::Vector2f(
            static_cast<float>(BOARD_WIDTH + MOVE_LOG_PANEL_WIDTH) / tsz.x,
            static_cast<float>(BOARD_HEIGHT) / tsz.y));
    }


    sf::Text menu_text(font, "Select Game Mode", 40);
    sf::Text singleplayer_text(font, "Singleplayer", 40);
    sf::Text multiplayer_text(font, "Multiplayer", 40);
    sf::Text aivsai_text(font, "AI vs AI", 40);
    sf::Text settings_text(font, "Settings", 32);
    sf::Text quit_text(font, "Quit", 40);
    sf::Text history_text(font, "Match History", 24);
    menu_text.setFillColor(sf::Color::Black);
    singleplayer_text.setFillColor(sf::Color::Black);
    multiplayer_text.setFillColor(sf::Color::Black);
    aivsai_text.setFillColor(sf::Color::Black);
    settings_text.setFillColor(sf::Color::Black);
    quit_text.setFillColor(sf::Color::Black);
    history_text.setFillColor(sf::Color(60, 60, 180));
    history_text.setStyle(sf::Text::Underlined);

    sf::FloatRect sb = singleplayer_text.getLocalBounds();
    sf::FloatRect mb = multiplayer_text.getLocalBounds();
    sf::FloatRect ab = aivsai_text.getLocalBounds();
    sf::FloatRect setb = settings_text.getLocalBounds();
    sf::FloatRect qb = quit_text.getLocalBounds();
    sf::FloatRect tb = menu_text.getLocalBounds();
    sf::FloatRect hb = history_text.getLocalBounds();

    sf::FloatRect single_rect(sf::Vector2f(BOARD_WIDTH / 2.f - sb.size.x / 2.f, 145.f),
                               sf::Vector2f(sb.size.x, sb.size.y + 10.f));
    sf::FloatRect multiplayer_rect(sf::Vector2f(BOARD_WIDTH / 2.f - mb.size.x / 2.f, 205.f),
                                    sf::Vector2f(mb.size.x, mb.size.y + 10.f));
    sf::FloatRect aivsai_rect(sf::Vector2f(BOARD_WIDTH / 2.f - ab.size.x / 2.f, 265.f),
                               sf::Vector2f(ab.size.x, ab.size.y + 10.f));
    sf::FloatRect settings_rect(sf::Vector2f(BOARD_WIDTH / 2.f - setb.size.x / 2.f, 325.f),
                                 sf::Vector2f(setb.size.x, setb.size.y + 10.f));
    sf::FloatRect quit_rect(sf::Vector2f(BOARD_WIDTH / 2.f - qb.size.x / 2.f, 385.f),
                             sf::Vector2f(qb.size.x, qb.size.y + 10.f));
    sf::FloatRect history_rect(sf::Vector2f(BOARD_WIDTH / 2.f - hb.size.x / 2.f, 445.f),
                                sf::Vector2f(hb.size.x, hb.size.y + 12.f));

    singleplayer_text.setPosition(sf::Vector2f(single_rect.position.x, single_rect.position.y));
    multiplayer_text.setPosition(sf::Vector2f(multiplayer_rect.position.x, multiplayer_rect.position.y));
    aivsai_text.setPosition(sf::Vector2f(aivsai_rect.position.x, aivsai_rect.position.y));
    settings_text.setPosition(sf::Vector2f(settings_rect.position.x, settings_rect.position.y));
    quit_text.setPosition(sf::Vector2f(quit_rect.position.x, quit_rect.position.y));
    history_text.setPosition(sf::Vector2f(history_rect.position.x, history_rect.position.y));
    menu_text.setPosition(sf::Vector2f(BOARD_WIDTH / 2.f - tb.size.x / 2.f, 80.f));

    while (window.isOpen()) {
        window.clear(sf::Color::White);
        if (has_menu_image) window.draw(*menu_sprite);
        window.draw(menu_text);
        window.draw(singleplayer_text);
        window.draw(multiplayer_text);
        window.draw(aivsai_text);
        window.draw(settings_text);
        window.draw(quit_text);
        window.draw(history_text);

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                std::exit(0);
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f pos = mapWindowPosition(window, mouse->position);
                if (single_rect.contains(pos)) return "singleplayer";
                if (multiplayer_rect.contains(pos)) return "multiplayer";
                if (aivsai_rect.contains(pos)) return "aivsai";
                if (settings_rect.contains(pos)) showSettings(window, font);
                if (history_rect.contains(pos)) {
                    showMatchHistory(window, font);
                }
                if (quit_rect.contains(pos)) {
                    window.close();
                    std::exit(0);
                }
            }
        }

        window.display();
        sf::sleep(sf::milliseconds(1000 / 60));
    }
    std::exit(0);
    return "singleplayer";
}

// màn hình lịch sử trận đấu: 3 bảng (singleplayer / multiplayer / AI vs AI)
// và tỉ lệ thắng (%) của từng AI trong chế độ AI vs AI
static void showMatchHistory(sf::RenderWindow& window, sf::Font& font) {
    std::vector<MatchRecord> all_records = loadMatchHistory();

    std::vector<MatchRecord> single_records, multi_records, aivsai_records;
    int negamax_wins = 0, idqs_wins = 0, aivsai_draws = 0;
    for (const auto& rec : all_records) {
        if (rec.mode == "singleplayer") {
            single_records.push_back(rec);
        } else if (rec.mode == "multiplayer") {
            multi_records.push_back(rec);
        } else if (rec.mode == "aivsai") {
            aivsai_records.push_back(rec);
            if (rec.result == "NegaMax wins") {
                negamax_wins++;
            } else if (rec.result == "IDQS wins") {
                idqs_wins++;
            } else {
                aivsai_draws++;
            }
        }
    }
    // mới nhất hiển thị trước
    std::reverse(single_records.begin(), single_records.end());
    std::reverse(multi_records.begin(), multi_records.end());
    std::reverse(aivsai_records.begin(), aivsai_records.end());

    const int aivsai_total = static_cast<int>(aivsai_records.size());
    const double negamax_rate = aivsai_total ? (100.0 * negamax_wins / aivsai_total) : 0.0;
    const double idqs_rate = aivsai_total ? (100.0 * idqs_wins / aivsai_total) : 0.0;
    const double draw_rate = aivsai_total ? (100.0 * aivsai_draws / aivsai_total) : 0.0;

    const float total_width = static_cast<float>(BOARD_WIDTH + MOVE_LOG_PANEL_WIDTH);
    const float col_width = total_width / 3.f;

    sf::Text title(font, "Match History", 30);
    title.setFillColor(sf::Color::Black);
    title.setStyle(sf::Text::Bold);
    sf::FloatRect tb = title.getLocalBounds();
    title.setPosition(sf::Vector2f(total_width / 2.f - tb.size.x / 2.f, 12.f));

    sf::Text back_text(font, "< Back", 20);
    back_text.setFillColor(sf::Color(70, 70, 70));
    back_text.setPosition(sf::Vector2f(12.f, 14.f));
    sf::FloatRect bb = back_text.getLocalBounds();
    sf::FloatRect back_rect(sf::Vector2f(12.f, 12.f), sf::Vector2f(bb.size.x + 16.f, bb.size.y + 16.f));

    struct Column {
        std::string header;
        const std::vector<MatchRecord>* data;
    };
    const std::vector<Column> columns = {
        {"Singleplayer", &single_records}, {"Multiplayer", &multi_records}, {"AI vs AI", &aivsai_records}};

    const size_t max_rows_shown = 12;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                std::exit(0);
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) return;
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f pos = mapWindowPosition(window, mouse->position);
                if (back_rect.contains(pos)) return;
            }
        }

        window.clear(sf::Color::White);
        window.draw(title);
        window.draw(back_text);

        for (size_t c = 0; c < columns.size(); ++c) {
            float x = c * col_width;

            if (c > 0) {
                sf::RectangleShape divider(sf::Vector2f(1.f, BOARD_HEIGHT - 60.f));
                divider.setPosition(sf::Vector2f(x, 55.f));
                divider.setFillColor(sf::Color(210, 210, 210));
                window.draw(divider);
            }

            sf::Text header(font, columns[c].header + "  (" +
                                        std::to_string(columns[c].data->size()) + ")",
                             18);
            header.setStyle(sf::Text::Bold);
            header.setFillColor(sf::Color::Black);
            header.setPosition(sf::Vector2f(x + 8.f, 58.f));
            window.draw(header);

            if (columns[c].data->empty()) {
                sf::Text none(font, "No matches yet", 13);
                none.setFillColor(sf::Color(150, 150, 150));
                none.setPosition(sf::Vector2f(x + 8.f, 90.f));
                window.draw(none);
                continue;
            }

            float y = 90.f;
            size_t shown = std::min(max_rows_shown, columns[c].data->size());
            for (size_t i = 0; i < shown; ++i) {
                const MatchRecord& rec = (*columns[c].data)[i];
                sf::Text row(font, rec.timestamp + "\n" + rec.result, 12);
                row.setFillColor(sf::Color(30, 30, 30));
                row.setPosition(sf::Vector2f(x + 8.f, y));
                window.draw(row);
                y += 32.f;
            }
            if (columns[c].data->size() > max_rows_shown) {
                sf::Text more(font,
                              "+ " + std::to_string(columns[c].data->size() - max_rows_shown) +
                                  " more",
                              12);
                more.setFillColor(sf::Color(150, 150, 150));
                more.setPosition(sf::Vector2f(x + 8.f, y));
                window.draw(more);
            }
        }

        // tỉ lệ thắng của từng AI trong chế độ AI vs AI
        std::ostringstream stats;
        stats << "AI vs AI winrate - NegaMax: " << std::fixed << std::setprecision(1)
              << negamax_rate << "%   IDQS: " << idqs_rate << "%   Draw: " << draw_rate
              << "%  (n=" << aivsai_total << ")";
        sf::Text stats_text(font, stats.str(), 14);
        stats_text.setFillColor(sf::Color::Black);
        sf::FloatRect stb = stats_text.getLocalBounds();
        stats_text.setPosition(sf::Vector2f(total_width / 2.f - stb.size.x / 2.f, BOARD_HEIGHT - 26.f));
        window.draw(stats_text);

        window.display();
        sf::sleep(sf::milliseconds(1000 / 60));
    }
    std::exit(0);
}

static void playMoveSound() {
#if defined(_WIN32)
    Beep(740, 65);
#else
    std::cout << '\a' << std::flush;
#endif
}

// vẽ bàn cờ
static void showSettings(sf::RenderWindow& window, sf::Font& font) {
    sf::FloatRect color_rect(sf::Vector2f(180.f, 120.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect time_rect(sf::Vector2f(180.f, 168.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect animation_rect(sf::Vector2f(180.f, 216.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect theme_rect(sf::Vector2f(180.f, 264.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect flip_rect(sf::Vector2f(180.f, 312.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect sound_rect(sf::Vector2f(180.f, 360.f), sf::Vector2f(400.f, 42.f));
    sf::FloatRect back_rect(sf::Vector2f(300.f, 420.f), sf::Vector2f(220.f, 42.f));

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                std::exit(0);
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Enter ||
                    key->code == sf::Keyboard::Key::Escape) return;
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f pos = mapWindowPosition(window, mouse->position);
                if (color_rect.contains(pos))
                    settings.human_white = !settings.human_white;
                else if (time_rect.contains(pos)) {
                    if (settings.think_time_ms == 500) settings.think_time_ms = 1500;
                    else if (settings.think_time_ms == 1500) settings.think_time_ms = 3000;
                    else settings.think_time_ms = 500;
                } else if (animation_rect.contains(pos)) {
                    if (settings.animation_scale == 0.f) settings.animation_scale = 0.5f;
                    else if (settings.animation_scale == 0.5f) settings.animation_scale = 1.f;
                    else if (settings.animation_scale == 1.f) settings.animation_scale = 2.f;
                    else settings.animation_scale = 0.f;
                } else if (theme_rect.contains(pos)) settings.dark_theme = !settings.dark_theme;
                else if (flip_rect.contains(pos)) settings.flipped = !settings.flipped;
                else if (sound_rect.contains(pos)) settings.sound_enabled = !settings.sound_enabled;
                else if (back_rect.contains(pos)) return;
            }
        }

        window.clear(settings.dark_theme ? sf::Color(35, 38, 45) : sf::Color(245, 245, 240));
        sf::Text title(font, "Game settings", 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(settings.dark_theme ? sf::Color::White : sf::Color::Black);
        title.setPosition(sf::Vector2f(BOARD_WIDTH / 2.f - title.getLocalBounds().size.x / 2.f, 65.f));
        window.draw(title);

        const std::string color_value = settings.human_white ? "White" : "Black";
        const std::string time_value = std::to_string(settings.think_time_ms) + " ms";
        const std::string animation_value =
            settings.animation_scale == 0.f ? "Off" :
            (settings.animation_scale == 0.5f ? "Fast" :
             (settings.animation_scale == 1.f ? "Normal" : "Slow"));
        const std::vector<std::pair<sf::FloatRect, std::string>> options = {
            {color_rect, "Your pieces: " + color_value},
            {time_rect, "AI thinking time: " + time_value},
            {animation_rect, "Animation: " + animation_value},
            {theme_rect, std::string("Board theme: ") + (settings.dark_theme ? "Dark" : "Light")},
            {flip_rect, std::string("Flip board: ") + (settings.flipped ? "On" : "Off")},
            {sound_rect, std::string("Sound: ") + (settings.sound_enabled ? "On" : "Off")},
            {back_rect, "Back to menu"}};
        for (size_t i = 0; i < options.size(); ++i) {
            const auto& option = options[i];
            sf::RectangleShape button(option.first.size);
            button.setPosition(option.first.position);
            button.setFillColor(settings.dark_theme ? sf::Color(70, 75, 85) : sf::Color(225, 225, 220));
            window.draw(button);
            sf::Text label(font, option.second, i == options.size() - 1 ? 20 : 18);
            label.setFillColor(settings.dark_theme ? sf::Color::White : sf::Color::Black);
            sf::FloatRect bounds = label.getLocalBounds();
            label.setPosition(sf::Vector2f(option.first.position.x +
                                               (option.first.size.x - bounds.size.x) / 2.f,
                                           option.first.position.y + 8.f));
            window.draw(label);
        }
        window.display();
        sf::sleep(sf::milliseconds(1000 / 60));
    }
}

static int boardScreenIndex(int index, bool flipped) {
    return flipped ? 7 - index : index;
}

static void drawBoard(sf::RenderWindow& window, const GameSettings& options) {
    colors[0] = options.dark_theme ? sf::Color(105, 115, 125) : sf::Color(235, 220, 190);
    colors[1] = options.dark_theme ? sf::Color(55, 65, 75) : sf::Color(145, 105, 75);
    for (int row = 0; row < DIMENSION; ++row) {
        for (int col = 0; col < DIMENSION; ++col) {
            sf::RectangleShape square(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
            square.setPosition(sf::Vector2f(col * SQUARE_SIZE, row * SQUARE_SIZE));
            square.setFillColor(colors[(row + col) % 2]);
            window.draw(square);
        }
    }
}

static void drawPieces(sf::RenderWindow& window,
                        const std::vector<std::vector<std::string>>& board, bool flipped) {
    for (int row = 0; row < DIMENSION; ++row) {
        for (int col = 0; col < DIMENSION; ++col) {
            const std::string& piece = board[row][col];
            if (piece != "--") {
                auto it = IMAGES.find(piece);
                if (it == IMAGES.end()) continue;
                sf::Sprite sprite(it->second);
                sf::Vector2u sz = it->second.getSize();
                if (sz.x > 0 && sz.y > 0) {
                    sprite.setScale(sf::Vector2f(static_cast<float>(SQUARE_SIZE) / sz.x,
                                                  static_cast<float>(SQUARE_SIZE) / sz.y));
                }
                sprite.setPosition(sf::Vector2f(boardScreenIndex(col, flipped) * SQUARE_SIZE,
                                                boardScreenIndex(row, flipped) * SQUARE_SIZE));
                window.draw(sprite);
            }
        }
    }
}
// highlight các ô nước đi 
static void highlightSquares(sf::RenderWindow& window, GameState& game_state,
                              const std::vector<Move>& valid_moves,
                              std::pair<int, int> square_selected,
                              const GameSettings& options) {
    if (!game_state.move_log.empty()) {
        const Move& last_move = game_state.move_log.back();
        sf::RectangleShape s(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
        s.setFillColor(sf::Color(0, 255, 0, 100));  // green, alpha 100
        s.setPosition(sf::Vector2f(boardScreenIndex(last_move.end_col, options.flipped) * SQUARE_SIZE,
                                   boardScreenIndex(last_move.end_row, options.flipped) * SQUARE_SIZE));
        window.draw(s);
    }
    if (game_state.in_check) {
        const auto king = game_state.white_to_move ? game_state.white_king_location
                                                   : game_state.black_king_location;
        sf::RectangleShape check_square(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
        check_square.setFillColor(sf::Color(230, 35, 35, 150));
        check_square.setPosition(sf::Vector2f(boardScreenIndex(king.second, options.flipped) * SQUARE_SIZE,
                                              boardScreenIndex(king.first, options.flipped) * SQUARE_SIZE));
        window.draw(check_square);
    }
    if (square_selected != std::make_pair(-1, -1)) {
        int row = square_selected.first;
        int col = square_selected.second;
        char turn = game_state.white_to_move ? 'w' : 'b';
        if (game_state.board[row][col][0] == turn) {
            sf::RectangleShape blue(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
            blue.setFillColor(sf::Color(0, 0, 255, 100));
            blue.setPosition(sf::Vector2f(boardScreenIndex(col, options.flipped) * SQUARE_SIZE,
                                          boardScreenIndex(row, options.flipped) * SQUARE_SIZE));
            window.draw(blue);

            sf::RectangleShape yellow(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
            yellow.setFillColor(sf::Color(255, 255, 0, 100));
            for (const auto& move : valid_moves) {
                if (move.start_row == row && move.start_col == col) {
                    yellow.setPosition(sf::Vector2f(
                        boardScreenIndex(move.end_col, options.flipped) * SQUARE_SIZE,
                        boardScreenIndex(move.end_row, options.flipped) * SQUARE_SIZE));
                    window.draw(yellow);
                }
            }
        }
    }
}
// vẽ trạng thái game 
static void drawGameState(sf::RenderWindow& window, GameState& game_state,
                           const std::vector<Move>& valid_moves,
                           std::pair<int, int> square_selected, sf::Font& font,
                           const GameSettings& options) {
    drawBoard(window, options);
    highlightSquares(window, game_state, valid_moves, square_selected, options);
    drawPieces(window, game_state.board, options.flipped);
    const sf::Color label_color = options.dark_theme ? sf::Color::White : sf::Color(45, 45, 45);
    for (int i = 0; i < DIMENSION; ++i) {
        const int screen = boardScreenIndex(i, options.flipped);
        sf::Text file_label(font, std::string(1, Move::cols_to_files.at(i)), 12);
        file_label.setFillColor(label_color);
        file_label.setPosition(sf::Vector2f(screen * SQUARE_SIZE + 3.f, BOARD_HEIGHT - 17.f));
        window.draw(file_label);
        sf::Text rank_label(font, std::string(1, Move::rows_to_ranks.at(i)), 12);
        rank_label.setFillColor(label_color);
        rank_label.setPosition(sf::Vector2f(3.f, screen * SQUARE_SIZE + 2.f));
        window.draw(rank_label);
    }
}

static void drawMoveLog(sf::RenderWindow& window, const GameState& game_state, sf::Font& font,
                        size_t scroll_offset, size_t review_ply,
                        const GameSettings& options, const std::string& status) {
    sf::RectangleShape panel(sf::Vector2f(MOVE_LOG_PANEL_WIDTH, MOVE_LOG_PANEL_HEIGHT));
    panel.setPosition(sf::Vector2f(BOARD_WIDTH, 0));
    panel.setFillColor(options.dark_theme ? sf::Color(28, 30, 35) : sf::Color(248, 248, 242));
    window.draw(panel);

    const sf::Color text_color = options.dark_theme ? sf::Color::White : sf::Color(25, 25, 25);
    const auto draw_button = [&](float x, float y, float width, const std::string& label) {
        sf::RectangleShape button(sf::Vector2f(width, 25.f));
        button.setPosition(sf::Vector2f(x, y));
        button.setFillColor(options.dark_theme ? sf::Color(75, 80, 90) : sf::Color(220, 220, 215));
        window.draw(button);
        sf::Text text(font, label, 11);
        text.setFillColor(text_color);
        sf::FloatRect bounds = text.getLocalBounds();
        text.setPosition(sf::Vector2f(x + (width - bounds.size.x) / 2.f, y + 4.f));
        window.draw(text);
    };
    draw_button(BOARD_WIDTH + 4.f, 6.f, 45.f, "Undo");
    draw_button(BOARD_WIDTH + 51.f, 6.f, 45.f, "New");
    draw_button(BOARD_WIDTH + 98.f, 6.f, 45.f, "Flip");
    draw_button(BOARD_WIDTH + 145.f, 6.f, 48.f, "Theme");
    draw_button(BOARD_WIDTH + 195.f, 6.f, 51.f, options.sound_enabled ? "Sound+" : "Sound-");
    draw_button(BOARD_WIDTH + 4.f, 35.f, 51.f, "< Prev");
    draw_button(BOARD_WIDTH + 59.f, 35.f, 51.f, "Next >");
    draw_button(BOARD_WIDTH + 114.f, 35.f, 53.f, "Live");
    draw_button(BOARD_WIDTH + 171.f, 35.f, 75.f, "Export");

    const auto& move_log = game_state.move_log;
    const size_t total_rows = (move_log.size() + 1) / 2;
    const size_t visible_rows = 14;
    for (size_t row = scroll_offset; row < total_rows && row < scroll_offset + visible_rows; ++row) {
        const size_t i = row * 2;
        std::ostringstream oss;
        oss << (row + 1) << ". " << move_log[i].toString() << " ";
        if (i + 1 < move_log.size()) {
            oss << move_log[i + 1].toString();
        }
        sf::RectangleShape row_bg(sf::Vector2f(MOVE_LOG_PANEL_WIDTH - 8.f, 24.f));
        row_bg.setPosition(sf::Vector2f(BOARD_WIDTH + 4.f, 68.f + (row - scroll_offset) * 26.f));
        if (review_ply != static_cast<size_t>(-1) && review_ply == std::min(move_log.size(), (row + 1) * 2))
            row_bg.setFillColor(options.dark_theme ? sf::Color(85, 95, 110) : sf::Color(205, 220, 235));
        else
            row_bg.setFillColor(options.dark_theme ? sf::Color(40, 43, 49) : sf::Color(238, 238, 230));
        window.draw(row_bg);
        sf::Text text_object(font, oss.str(), 14);
        text_object.setFillColor(text_color);
        text_object.setPosition(sf::Vector2f(BOARD_WIDTH + 8.f, 70.f + (row - scroll_offset) * 26.f));
        window.draw(text_object);
    }
    sf::Text help(font, "Click a turn to review | Wheel: scroll", 11);
    help.setFillColor(options.dark_theme ? sf::Color(190, 190, 190) : sf::Color(90, 90, 90));
    help.setPosition(sf::Vector2f(BOARD_WIDTH + 5.f, 438.f));
    window.draw(help);
    sf::Text status_text(font, status, 11);
    status_text.setFillColor(options.dark_theme ? sf::Color(220, 220, 160) : sf::Color(90, 70, 20));
    status_text.setPosition(sf::Vector2f(BOARD_WIDTH + 5.f, 458.f));
    window.draw(status_text);
}

static void drawEndGameText(sf::RenderWindow& window, sf::Font& font, const std::string& text) {
    sf::Text text_object(font, text, 32);
    text_object.setStyle(sf::Text::Bold);
    sf::FloatRect b = text_object.getLocalBounds();
    float x = BOARD_WIDTH / 2.f - b.size.x / 2.f;
    float y = BOARD_HEIGHT / 2.f - b.size.y / 2.f;

    text_object.setFillColor(sf::Color(128, 128, 128));  
    text_object.setPosition(sf::Vector2f(x, y));
    window.draw(text_object);

    text_object.setFillColor(sf::Color::Black);
    text_object.setPosition(sf::Vector2f(x + 2, y + 2));
    window.draw(text_object);
}

static void animateMove(const Move& move, sf::RenderWindow& window,
                         const std::vector<std::vector<std::string>>& board,
                         sf::Clock& frame_clock, const GameSettings& options) {
    int d_row = move.end_row - move.start_row;
    int d_col = move.end_col - move.start_col;
    int frames_per_square = 10;
    int frame_count = static_cast<int>((std::abs(d_row) + std::abs(d_col)) *
                                       frames_per_square * options.animation_scale);
    if (frame_count == 0) frame_count = 1;

    for (int frame = 0; frame <= frame_count; ++frame) {
        float row = move.start_row + d_row * static_cast<float>(frame) / frame_count;
        float col = move.start_col + d_col * static_cast<float>(frame) / frame_count;

        drawBoard(window, options);
        drawPieces(window, board, options.flipped);

        sf::Color color = colors[(move.end_row + move.end_col) % 2];
        sf::RectangleShape end_square(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
        end_square.setPosition(sf::Vector2f(boardScreenIndex(move.end_col, options.flipped) * SQUARE_SIZE,
                                            boardScreenIndex(move.end_row, options.flipped) * SQUARE_SIZE));
        end_square.setFillColor(color);
        window.draw(end_square);

        if (move.piece_captured != "--") {
            auto it = IMAGES.find(move.piece_captured);
            if (it != IMAGES.end()) {
                sf::Sprite captured_sprite(it->second);
                sf::Vector2u sz = it->second.getSize();
                if (sz.x > 0 && sz.y > 0) {
                    captured_sprite.setScale(sf::Vector2f(static_cast<float>(SQUARE_SIZE) / sz.x,
                                                           static_cast<float>(SQUARE_SIZE) / sz.y));
                }
                captured_sprite.setPosition(sf::Vector2f(
                    boardScreenIndex(move.end_col, options.flipped) * SQUARE_SIZE,
                    boardScreenIndex(move.end_row, options.flipped) * SQUARE_SIZE));
                window.draw(captured_sprite);
            }
        }

        auto it = IMAGES.find(move.piece_moved);
        if (it != IMAGES.end()) {
            sf::Sprite moving_sprite(it->second);
            sf::Vector2u sz = it->second.getSize();
            if (sz.x > 0 && sz.y > 0) {
                moving_sprite.setScale(sf::Vector2f(static_cast<float>(SQUARE_SIZE) / sz.x,
                                                     static_cast<float>(SQUARE_SIZE) / sz.y));
            }
            if (options.flipped) {
                moving_sprite.setPosition(sf::Vector2f((7.f - col) * SQUARE_SIZE,
                                                       (7.f - row) * SQUARE_SIZE));
            } else {
                moving_sprite.setPosition(sf::Vector2f(col * SQUARE_SIZE, row * SQUARE_SIZE));
            }
            window.draw(moving_sprite);
        }

        window.display();
        sf::sleep(sf::milliseconds(1000 / 60) -
                  sf::milliseconds(std::min<std::int32_t>(16, frame_clock.getElapsedTime().asMilliseconds())));
        frame_clock.restart();
    }
}

static char choosePromotionPiece(sf::RenderWindow& window, sf::Font& font, char color) {
    const std::vector<std::pair<char, std::string>> choices = {
        {'Q', "Queen"}, {'R', "Rook"}, {'B', "Bishop"}, {'N', "Knight"}};
    std::vector<sf::FloatRect> buttons;
    for (size_t i = 0; i < choices.size(); ++i) {
        buttons.emplace_back(sf::Vector2f(90.f + i * 105.f, 230.f),
                             sf::Vector2f(95.f, 70.f));
    }

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                std::exit(0);
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) return 'Q';
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                const sf::Vector2f pos = mapWindowPosition(window, mouse->position);
                for (size_t i = 0; i < buttons.size(); ++i) {
                    if (buttons[i].contains(pos)) return choices[i].first;
                }
            }
        }

        window.clear(sf::Color(30, 30, 35, 235));
        sf::Text title(font, "Choose promotion", 26);
        title.setFillColor(sf::Color::White);
        title.setPosition(sf::Vector2f(BOARD_WIDTH / 2.f - title.getLocalBounds().size.x / 2.f, 165.f));
        window.draw(title);
        for (size_t i = 0; i < choices.size(); ++i) {
            sf::RectangleShape button(buttons[i].size);
            button.setPosition(buttons[i].position);
            button.setFillColor(sf::Color(220, 220, 210));
            window.draw(button);
            const std::string label = std::string(1, color) + choices[i].first + "\n" + choices[i].second;
            sf::Text text(font, label, 15);
            text.setFillColor(sf::Color::Black);
            text.setPosition(sf::Vector2f(buttons[i].position.x + 8.f,
                                          buttons[i].position.y + 12.f));
            window.draw(text);
        }
        window.display();
    }
    return 'Q';
}

static bool exportHistory(const GameState& game_state, std::string& status) {
    std::time_t now = std::time(nullptr);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now);
#else
    localtime_r(&now, &tm_buf);
#endif
    std::ostringstream filename;
    filename << "chess_history_" << std::put_time(&tm_buf, "%Y%m%d_%H%M%S") << ".txt";
    std::ofstream out(filename.str());
    if (!out.is_open()) {
        status = "Export failed: cannot create file.";
        return false;
    }

    out << "Match history\n";
    for (const MatchRecord& record : loadMatchHistory())
        out << record.mode << " | " << record.timestamp << " | " << record.result << '\n';
    out << "\nCurrent game\n";
    for (size_t i = 0; i < game_state.move_log.size(); i += 2) {
        out << (i / 2 + 1) << ". " << game_state.move_log[i].toString();
        if (i + 1 < game_state.move_log.size())
            out << ' ' << game_state.move_log[i + 1].toString();
        out << '\n';
    }
    if (!out) {
        status = "Export failed while writing file.";
        return false;
    }
    status = "Saved " + filename.str();
    return true;
}

static void undoTurn(GameState& game_state, const std::string& game_mode,
                     bool human_white) {
    if (game_state.move_log.empty()) return;
    game_state.undoMove();
    if (game_mode == "singleplayer") {
        while (!game_state.move_log.empty() &&
               game_state.white_to_move != human_white) {
            game_state.undoMove();
        }
    }
}

// vòng lặp chính
int main() {
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(BOARD_WIDTH + MOVE_LOG_PANEL_WIDTH, BOARD_HEIGHT)),
                             "Chess");

    sf::Font font;
    if (!loadAnyFont(font)) {
        fprintf(stderr,
                "Khong tim thay font chu. Hay dat file 'arial.ttf' cung thu muc voi file thuc thi.\n");
    }

    while (window.isOpen()) {
        std::string game_mode = showMenu(window, font);

        window.clear(sf::Color::White);
        GameState game_state;
        ChessAI::resetPositionHistory();
        std::vector<Move> valid_moves = game_state.getValidMoves();
        bool move_made = false;
        bool animate = false;
        loadImages();

        std::pair<int, int> square_selected(-1, -1);
        std::vector<std::pair<int, int>> player_clicks;
        bool game_over = false;
        bool ai_thinking = false;
        bool move_undone = false;

        bool player_one = settings.human_white;
        bool player_two = !settings.human_white;
        if (game_mode == "multiplayer") {
            player_one = true;
            player_two = true;
        } else if (game_mode == "aivsai") {
            // cả 2 bên đều do máy chơi: Trắng = NegaMax, Đen = IDQS (Iterative Deepening + Quiescence)
            player_one = false;
            player_two = false;
        }

        // trạng thái cho luồng AI 
        std::thread ai_thread;
        std::atomic<bool> ai_done(false);
        bool ai_found_move = false;
        Move ai_move({0, 0}, {0, 0}, game_state.board);  

        sf::Clock game_clock;   
        sf::Clock anim_clock;   
        size_t review_ply = static_cast<size_t>(-1);
        size_t review_scroll = 0;
        std::string status;

        bool running = true;
        while (running && window.isOpen()) {
            bool human_turn = (game_state.white_to_move && player_one) ||
                               (!game_state.white_to_move && player_two);

            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    window.close();
                    break;
                }
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (review_ply != static_cast<size_t>(-1)) review_ply = static_cast<size_t>(-1);
                        else running = false;
                    } else if (key->code == sf::Keyboard::Key::Z && !ai_thinking) {
                        undoTurn(game_state, game_mode, settings.human_white);
                        ChessAI::resetPositionHistory();
                        valid_moves = game_state.getValidMoves();
                        move_made = false;
                        animate = false;
                        game_over = false;
                        move_undone = true;
                        review_ply = static_cast<size_t>(-1);
                        square_selected = {-1, -1};
                        player_clicks.clear();
                    } else if (key->code == sf::Keyboard::Key::R && !ai_thinking) {
                        game_state = GameState();
                        ChessAI::resetPositionHistory();
                        valid_moves = game_state.getValidMoves();
                        square_selected = {-1, -1};
                        player_clicks.clear();
                        move_made = false;
                        animate = false;
                        game_over = false;
                        move_undone = true;
                        review_ply = static_cast<size_t>(-1);
                        review_scroll = 0;
                        status.clear();
                    } else if (key->code == sf::Keyboard::Key::F) {
                        settings.flipped = !settings.flipped;
                    } else if (key->code == sf::Keyboard::Key::T) {
                        settings.dark_theme = !settings.dark_theme;
                    } else if (key->code == sf::Keyboard::Key::S) {
                        settings.sound_enabled = !settings.sound_enabled;
                    } else if (key->code == sf::Keyboard::Key::E) {
                        exportHistory(game_state, status);
                    } else if (key->code == sf::Keyboard::Key::Left) {
                        if (review_ply == static_cast<size_t>(-1))
                            review_ply = game_state.move_log.size();
                        review_ply = review_ply > 2 ? review_ply - 2 : 0;
                    } else if (key->code == sf::Keyboard::Key::Right) {
                        if (review_ply != static_cast<size_t>(-1))
                            review_ply = std::min(game_state.move_log.size(), review_ply + 2);
                    }
                } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    const sf::Vector2f position = mapWindowPosition(window, wheel->position);
                    if (position.x >= static_cast<float>(BOARD_WIDTH) &&
                        position.y >= 68.f && position.y < 433.f) {
                        const size_t total_rows = (game_state.move_log.size() + 1) / 2;
                        const size_t max_scroll = total_rows > 14 ? total_rows - 14 : 0;
                        if (wheel->delta < 0 && review_scroll < max_scroll) ++review_scroll;
                        else if (wheel->delta > 0 && review_scroll > 0) --review_scroll;
                    }
                } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    const sf::Vector2f position = mapWindowPosition(window, mouse->position);
                    const int x = static_cast<int>(position.x);
                    const int y = static_cast<int>(position.y);
                    if (x >= static_cast<int>(BOARD_WIDTH)) {
                        const int panel_x = x - static_cast<int>(BOARD_WIDTH);
                        if (y >= 6 && y < 31) {
                            if (panel_x >= 4 && panel_x < 49 && !ai_thinking) {
                                undoTurn(game_state, game_mode, settings.human_white);
                                ChessAI::resetPositionHistory();
                                valid_moves = game_state.getValidMoves();
                                game_over = false;
                                review_ply = static_cast<size_t>(-1);
                                move_undone = true;
                                move_made = false;
                                animate = false;
                                square_selected = {-1, -1};
                                player_clicks.clear();
                            } else if (panel_x >= 51 && panel_x < 96 && !ai_thinking) {
                                game_state = GameState();
                                ChessAI::resetPositionHistory();
                                valid_moves = game_state.getValidMoves();
                                game_over = false;
                                move_undone = true;
                                review_ply = static_cast<size_t>(-1);
                                review_scroll = 0;
                                status.clear();
                                move_made = false;
                                animate = false;
                                square_selected = {-1, -1};
                                player_clicks.clear();
                            } else if (panel_x >= 98 && panel_x < 143)
                                settings.flipped = !settings.flipped;
                            else if (panel_x >= 145 && panel_x < 193)
                                settings.dark_theme = !settings.dark_theme;
                            else if (panel_x >= 195 && panel_x < 246)
                                settings.sound_enabled = !settings.sound_enabled;
                        } else if (y >= 35 && y < 62) {
                            if (panel_x >= 4 && panel_x < 55) {
                                if (review_ply == static_cast<size_t>(-1))
                                    review_ply = game_state.move_log.size();
                                review_ply = review_ply > 2 ? review_ply - 2 : 0;
                            } else if (panel_x >= 59 && panel_x < 110) {
                                if (review_ply != static_cast<size_t>(-1))
                                    review_ply = std::min(game_state.move_log.size(), review_ply + 2);
                            } else if (panel_x >= 114 && panel_x < 167)
                                review_ply = static_cast<size_t>(-1);
                            else if (panel_x >= 171 && panel_x < 246)
                                exportHistory(game_state, status);
                        } else if (y >= 68 && y < 432) {
                            const size_t row = review_scroll + static_cast<size_t>((y - 68) / 26);
                            if (row < (game_state.move_log.size() + 1) / 2)
                                review_ply = std::min(game_state.move_log.size(), (row + 1) * 2);
                        }
                    } else if (human_turn && !game_over && !ai_thinking &&
                               review_ply == static_cast<size_t>(-1) &&
                               x >= 0 && y >= 0 && x < static_cast<int>(BOARD_WIDTH) &&
                               y < static_cast<int>(BOARD_HEIGHT)) {
                        int col = x / SQUARE_SIZE;
                        int row = y / SQUARE_SIZE;
                        if (settings.flipped) {
                            row = 7 - row;
                            col = 7 - col;
                        }
                        if (square_selected == std::make_pair(row, col) || col >= 8) {
                            square_selected = {-1, -1};
                            player_clicks.clear();
                        } else {
                            square_selected = {row, col};
                            player_clicks.push_back(square_selected);
                        }
                        if (player_clicks.size() == 2) {
                            Move move(player_clicks[0], player_clicks[1], game_state.board);
                            for (const auto& vm : valid_moves) {
                                if (move == vm) {
                                    Move chosen = vm;
                                    if (chosen.is_pawn_promotion)
                                        chosen.promotion_piece = choosePromotionPiece(
                                            window, font, chosen.piece_moved[0]);
                                    game_state.makeMove(chosen);
                                    move_made = true;
                                    animate = true;
                                    square_selected = {-1, -1};
                                    player_clicks.clear();
                                    break;
                                }
                            }
                            if (!move_made) {
                                player_clicks = {square_selected};
                            }
                        }
                    }
                }
            }
            if (!window.isOpen()) break;

            // SINGLEPLAYER hoặc AI VS AI: lượt của (các) AI
            bool ai_mode_turn = !game_over && !human_turn && !move_undone &&
                                 (game_mode == "singleplayer" || game_mode == "aivsai");
            if (ai_mode_turn) {
                // Trong chế độ AI vs AI: Trắng dùng NegaMax (engine gốc), Đen dùng IDQS (engine mới).
                bool use_idqs = (game_mode == "aivsai" && !game_state.white_to_move);
                if (!ai_thinking) {
                    ai_thinking = true;
                    ai_done = false;
                    ai_found_move = false;
                    if (ai_thread.joinable()) ai_thread.join();
                    if (use_idqs || game_mode == "singleplayer") {
                        ai_thread = std::thread(ChessAI::findBestMoveIterativeDeepening, game_state,
                                                 valid_moves, &ai_move, &ai_found_move, &ai_done,
                                                 settings.think_time_ms);
                    } else {
                        ai_thread = std::thread(ChessAI::findBestMove, game_state, valid_moves,
                                                 &ai_move, &ai_found_move, &ai_done);
                    }
                }
                if (ai_done.load()) {
                    if (ai_thread.joinable()) ai_thread.join();
                    Move chosen = ai_found_move ? ai_move : ChessAI::findRandomMove(valid_moves);
                    game_state.makeMove(chosen);
                    move_made = true;
                    animate = true;
                    ai_thinking = false;
                    review_ply = static_cast<size_t>(-1);
                }
            }

            // cập nhật sau khi di chuyển
            if (move_made) {
                if (animate && settings.animation_scale > 0.f) {
                    animateMove(game_state.move_log.back(), window, game_state.board, anim_clock, settings);
                }
                if (settings.sound_enabled) playMoveSound();
                valid_moves = game_state.getValidMoves();
                const size_t total_rows = (game_state.move_log.size() + 1) / 2;
                review_scroll = total_rows > 14 ? total_rows - 14 : 0;
                move_made = false;
                animate = false;
                move_undone = false;
            }

            GameState display_state = game_state;
            std::vector<Move> display_moves = valid_moves;
            if (review_ply != static_cast<size_t>(-1)) {
                while (display_state.move_log.size() > review_ply) display_state.undoMove();
                display_moves = display_state.getValidMoves();
            }
            drawGameState(window, display_state, display_moves,
                          review_ply == static_cast<size_t>(-1) ? square_selected :
                                                                  std::make_pair(-1, -1),
                          font, settings);
            drawMoveLog(window, game_state, font, review_scroll, review_ply, settings, status);
            if (game_mode == "aivsai") {
                sf::Text engines_text(font, "White: NegaMax   Black: IDQS", 11);
                engines_text.setFillColor(settings.dark_theme ? sf::Color::White : sf::Color::Black);
                engines_text.setPosition(sf::Vector2f(BOARD_WIDTH + 5.f, BOARD_HEIGHT - 20.f));
                window.draw(engines_text);
            }

            // kết thúc trận
            const bool finished = game_state.checkmate || game_state.stalemate;
            if (finished && !game_over) {
                game_over = true;
                std::string winner = "Draw";
                if (game_state.checkmate) {
                    winner = game_state.white_to_move ? "Black" : "White";
                }
                printf(" Game Over - %s wins!\n", winner.c_str());

                // lưu kết quả trận đấu vào lịch sử
                std::string history_result;
                if (winner == "Draw") {
                    history_result = "Draw";
                } else if (game_mode == "aivsai") {
                    // Trắng = NegaMax, Đen = IDQS (xem thiết lập ở phần khởi tạo game_mode)
                    history_result = (winner == "White") ? "NegaMax wins" : "IDQS wins";
                } else if (game_mode == "singleplayer") {
                    const bool human_won = (winner == "White") == settings.human_white;
                    history_result = human_won ? "You win" : "AI wins";
                } else {
                    history_result = winner + " wins";
                }
                appendMatchRecord(game_mode, history_result);
            }
            if (finished) {
                std::string winner = game_state.checkmate
                                         ? (game_state.white_to_move ? "Black" : "White")
                                         : "Draw";
                drawEndGameText(window, font,
                                winner != "Draw" ? (winner + " wins by checkmate") : "Stalemate");
            }

            sf::sleep(sf::milliseconds(std::max<std::int32_t>(
                0, (1000 / MAX_FPS) - game_clock.getElapsedTime().asMilliseconds())));
            game_clock.restart();
            window.display();
        }

        if (ai_thread.joinable()) ai_thread.join();
    }

    return 0;
}
