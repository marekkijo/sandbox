#include "game.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace tictactoe3d {
namespace {
constexpr int win_score = 1'000'000;
constexpr int node_budget = 150'000; // a move stays well under a second in the browser

int power_of_four(const int count) { return 1 << (2 * count); }
} // namespace

Game::Game(const int size, const bool center_forbidden_first)
    : size_{std::clamp(size, 3, 5)}
    , center_forbidden_first_{center_forbidden_first} {
  cells_.assign(static_cast<std::size_t>(cell_count()), Mark::None);
  lines_of_cell_.resize(cells_.size());

  // Thirteen directions, each once: the first coordinate that is not 0 is positive.
  for (auto dx = -1; dx <= 1; ++dx) {
    for (auto dy = -1; dy <= 1; ++dy) {
      for (auto dz = -1; dz <= 1; ++dz) {
        const auto first = dx != 0 ? dx : (dy != 0 ? dy : dz);
        if (first <= 0) {
          continue;
        }
        // A line crosses the whole cube: along an axis that moves it starts at one side.
        for (auto z = 0; z < size_; ++z) {
          for (auto y = 0; y < size_; ++y) {
            for (auto x = 0; x < size_; ++x) {
              const auto starts = [this](const int d, const int c) {
                return d == 0 || (d > 0 && c == 0) || (d < 0 && c == size_ - 1);
              };
              if (!starts(dx, x) || !starts(dy, y) || !starts(dz, z)) {
                continue;
              }
              auto line = std::vector<int>{};
              for (auto k = 0; k < size_; ++k) {
                line.push_back(index(x + k * dx, y + k * dy, z + k * dz));
              }
              for (const auto cell : line) {
                lines_of_cell_[static_cast<std::size_t>(cell)].push_back(static_cast<int>(lines_.size()));
              }
              lines_.push_back(std::move(line));
            }
          }
        }
      }
    }
  }
}

int Game::size() const { return size_; }

int Game::cell_count() const { return size_ * size_ * size_; }

int Game::index(const int x, const int y, const int z) const { return x + size_ * (y + size_ * z); }

std::array<int, 3> Game::coordinates(const int index) const {
  return {index % size_, (index / size_) % size_, index / (size_ * size_)};
}

Mark Game::at(const int index) const { return cells_[static_cast<std::size_t>(index)]; }

Mark Game::turn() const { return history_.size() % 2 == 0 ? Mark::X : Mark::O; }

int Game::moves_made() const { return static_cast<int>(history_.size()); }

bool Game::over() const { return winner_ != Mark::None || moves_made() == cell_count(); }

Mark Game::winner() const { return winner_; }

const std::vector<int> &Game::winning_line() const { return winning_line_; }

const std::vector<std::vector<int>> &Game::lines() const { return lines_; }

bool Game::can_play(const int index) const {
  if (index < 0 || index >= cell_count() || over() || at(index) != Mark::None) {
    return false;
  }
  // In 3 x 3 x 3 the first player who takes the center cannot lose: the rule can forbid it as the first move.
  if (center_forbidden_first_ && size_ % 2 == 1 && history_.empty()) {
    const auto middle = size_ / 2;
    return index != this->index(middle, middle, middle);
  }
  return true;
}

bool Game::play(const int index) {
  if (!can_play(index)) {
    return false;
  }
  cells_[static_cast<std::size_t>(index)] = turn();
  history_.push_back(index);
  find_winner();
  return true;
}

void Game::undo() {
  if (history_.empty()) {
    return;
  }
  cells_[static_cast<std::size_t>(history_.back())] = Mark::None;
  history_.pop_back();
  winner_ = Mark::None;
  winning_line_.clear();
}

int Game::last_move() const { return history_.empty() ? -1 : history_.back(); }

void Game::find_winner() {
  // Only the lines through the last move can have been completed by it.
  const auto cell = history_.back();
  const auto mark = at(cell);
  for (const auto line_index : lines_of_cell_[static_cast<std::size_t>(cell)]) {
    const auto &line = lines_[static_cast<std::size_t>(line_index)];
    if (std::ranges::all_of(line, [&](const int c) { return at(c) == mark; })) {
      winner_ = mark;
      winning_line_ = line;
      return;
    }
  }
}

std::optional<int> Computer::choose(const Game &game, const Level level) {
  if (game.over()) {
    return std::nullopt;
  }
  auto board = game;
  const auto me = board.turn();
  auto moves = ordered_moves(board, static_cast<std::size_t>(board.cell_count()));
  if (moves.empty()) {
    return std::nullopt;
  }

  // A win now, then a block of the opponent's win, at every level.
  for (const auto move : moves) {
    board.play(move);
    const auto won = board.winner() == me;
    board.undo();
    if (won) {
      return move;
    }
  }
  for (const auto &line : game.lines()) {
    auto theirs = 0;
    auto empties = 0;
    auto empty = -1;
    for (const auto c : line) {
      if (game.at(c) == opponent(me)) {
        ++theirs;
      } else if (game.at(c) == Mark::None) {
        ++empties;
        empty = c;
      }
    }
    if (theirs == game.size() - 1 && empties == 1 && game.can_play(empty)) {
      return empty;
    }
  }

  if (level == Level::Easy) {
    // The better half of the moves, by chance.
    const auto count = std::max<std::size_t>(1, moves.size() / 2);
    return moves[std::uniform_int_distribution<std::size_t>{0, count - 1}(random_)];
  }

  const auto max_depth = level == Level::Normal ? 2 : (game.size() == 3 ? 8 : 5);
  const auto width = level == Level::Normal ? std::size_t{8} : std::size_t{12};
  auto best = moves.front();
  // Deeper and deeper while the budget lasts; the result of the last full depth counts.
  for (auto depth = 1; depth <= max_depth; ++depth) {
    nodes_ = 0;
    auto alpha = -std::numeric_limits<int>::max();
    auto depth_best = moves.front();
    auto completed = true;
    for (const auto move : ordered_moves(board, width)) {
      board.play(move);
      const auto score = -search(board, depth - 1, -std::numeric_limits<int>::max(), -alpha, opponent(me));
      board.undo();
      if (score > alpha) {
        alpha = score;
        depth_best = move;
      }
      if (nodes_ > node_budget) {
        completed = false;
        break;
      }
    }
    if (!completed) {
      break;
    }
    best = depth_best;
    if (alpha >= win_score / 2) {
      break;
    }
  }
  return best;
}

int Computer::search(Game &game, const int depth, int alpha, int beta, const Mark me) {
  ++nodes_;
  if (game.winner() != Mark::None) {
    // The player who just moved won: bad for the one to move now. Sooner is worse.
    return -win_score - depth;
  }
  if (game.over()) {
    return 0;
  }
  if (depth == 0 || nodes_ > node_budget) {
    return evaluate(game, me);
  }
  for (const auto move : ordered_moves(game, 10)) {
    game.play(move);
    const auto score = -search(game, depth - 1, -beta, -alpha, opponent(me));
    game.undo();
    alpha = std::max(alpha, score);
    if (alpha >= beta) {
      break;
    }
  }
  return alpha;
}

int Computer::evaluate(const Game &game, const Mark me) const {
  auto score = 0;
  for (const auto &line : game.lines()) {
    auto mine = 0;
    auto theirs = 0;
    for (const auto c : line) {
      const auto mark = game.at(c);
      mine += mark == me ? 1 : 0;
      theirs += mark == opponent(me) ? 1 : 0;
    }
    if (mine > 0 && theirs == 0) {
      score += power_of_four(mine);
    } else if (theirs > 0 && mine == 0) {
      score -= power_of_four(theirs) + power_of_four(theirs) / 4;
    }
  }
  return score;
}

std::vector<int> Computer::ordered_moves(const Game &game, const std::size_t limit) const {
  auto moves = std::vector<std::pair<int, int>>{};
  for (auto cell = 0; cell < game.cell_count(); ++cell) {
    if (game.can_play(cell)) {
      moves.emplace_back(move_score(game, cell), cell);
    }
  }
  std::ranges::sort(moves, std::greater{});
  auto result = std::vector<int>{};
  for (std::size_t i = 0; i < moves.size() && i < limit; ++i) {
    result.push_back(moves[i].second);
  }
  return result;
}

int Computer::move_score(const Game &game, const int cell) const {
  // A cell is worth the lines through it that are still open to one player, more the fuller they are.
  const auto me = game.turn();
  auto score = 0;
  for (const auto &line : game.lines()) {
    if (std::ranges::find(line, cell) == line.end()) {
      continue;
    }
    auto mine = 0;
    auto theirs = 0;
    for (const auto c : line) {
      mine += game.at(c) == me ? 1 : 0;
      theirs += game.at(c) == opponent(me) ? 1 : 0;
    }
    if (theirs == 0) {
      score += power_of_four(mine) + 1;
    }
    if (mine == 0) {
      score += power_of_four(theirs);
    }
  }
  return score;
}
} // namespace tictactoe3d
