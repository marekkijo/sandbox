#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace tictactoe3d {
enum class Mark : std::uint8_t {
  None,
  X,
  O
};

constexpr Mark opponent(const Mark mark) { return mark == Mark::X ? Mark::O : Mark::X; }

/**
 * @brief The rules: a cube of size³ cells, X starts, a full line of one mark in any direction wins, through the
 * center and across the diagonals of the whole cube too.
 */
class Game {
public:
  explicit Game(const int size = 3, const bool center_forbidden_first = false);

  int size() const;
  int cell_count() const;
  int index(const int x, const int y, const int z) const;
  std::array<int, 3> coordinates(const int index) const;

  Mark at(const int index) const;
  Mark turn() const;
  int moves_made() const;
  bool over() const;
  Mark winner() const;
  const std::vector<int> &winning_line() const;
  const std::vector<std::vector<int>> &lines() const;

  /**
   * @brief True when the cell is empty, the game goes on and the rules allow it now.
   */
  bool can_play(const int index) const;

  /**
   * @brief Puts the mark of the player to move into the cell. Returns false when that is not allowed.
   */
  bool play(const int index);

  /**
   * @brief Takes the last move back.
   */
  void undo();

  int last_move() const;

private:
  void find_winner();

  int size_{3};
  bool center_forbidden_first_{};
  std::vector<Mark> cells_{};
  std::vector<std::vector<int>> lines_{};
  std::vector<std::vector<int>> lines_of_cell_{};
  std::vector<int> history_{};
  Mark winner_{Mark::None};
  std::vector<int> winning_line_{};
};

/**
 * @brief The computer player: minimax with alpha-beta pruning over the moves that look best, scored by the lines
 * still open to one player only.
 */
class Computer {
public:
  enum class Level {
    Easy,
    Normal,
    Hard
  };

  /**
   * @brief The move for the player to move, or nothing when the game is over.
   */
  std::optional<int> choose(const Game &game, const Level level);

private:
  int search(Game &game, const int depth, int alpha, int beta, const Mark me);
  int evaluate(const Game &game, const Mark me) const;
  std::vector<int> ordered_moves(const Game &game, const std::size_t limit) const;
  int move_score(const Game &game, const int cell) const;

  std::mt19937 random_{std::random_device{}()};
  int nodes_{};
};
} // namespace tictactoe3d
