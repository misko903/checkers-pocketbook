// One game: its settings, moves, result and the text it is stored as.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "rules.h"

namespace dama {

struct Settings {
    Variant variant = Variant::Slovak;
    bool reader = true;       // the opponent is the reader, else a second player
    int human = WHITE_SIDE;   // against the reader
    int level = 2;            // from 0; stored one lower, as before the level for children was added
    int fewer = 0;            // men missing at the start, see startBoard
    std::string text() const;
    bool parse(const std::string& s);
};

enum class Result { Open, White, Black, Draw };
enum class End { None, Captured, Blocked, Repeated, Quiet };  // why

class Game {
public:
    explicit Game(const Settings& s = Settings());
    const Settings& settings() const { return s_; }
    const Rules& rules() const { return rulesOf(s_.variant); }
    const Board& board() const { return boards_.back(); }
    int side() const { return moves_.size() % 2 ? -rules().first : rules().first; }
    bool readersTurn() const { return result_ == Result::Open && s_.reader && side() != s_.human; }
    Result result() const { return result_; }
    End end() const { return end_; }
    const Board& boardAt(size_t move) const { return boards_[move]; }  // after so many moves
    bool hinted() const { return hinted_; }  // the reader suggested a move in this game
    void setHinted() { hinted_ = true; }
    const std::vector<Move>& moves() const { return moves_; }
    const std::vector<Move>& legal() const { return legal_; }  // with all ways of a capture
    const std::vector<uint64_t>& history() const { return hashes_; }
    bool play(const Move& m);  // false when it is not legal
    bool canUndo() const { return undoCount() > 0; }
    void undo();  // against the reader back to the player's own move
    bool canRedo() const { return !undone_.empty(); }
    void redo();  // what the last undo took back; another move forgets it

    std::string save() const;
    static bool load(const std::string& text, Game& out);

private:
    int undoCount() const;
    void update();
    Settings s_;
    std::vector<Board> boards_;
    std::vector<uint64_t> hashes_;
    std::vector<Move> moves_, legal_, undone_;
    Result result_ = Result::Open;
    End end_ = End::None;
    bool hinted_ = false;
};

}  // namespace dama
