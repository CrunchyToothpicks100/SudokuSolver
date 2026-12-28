#include <array>
#include <cstdio>
#include <vector>

#ifdef SUDOKU_DEBUG
#define DEBUG_PRINT(...) std::printf(__VA_ARGS__)
#else
#define DEBUG_PRINT(...) ((void)0)
#endif

using namespace std;
using Mask128 = __uint128_t;
using Board = array<char, 81>;

constexpr array<Mask128, 81> makeLocMasks() {
  array<Mask128, 81> masks{};

  constexpr Mask128 base = Mask128(1);

  for (int i = 0; i < 81; ++i) {
    masks[i] = base << i;
  }

  return masks;
}

constexpr static auto locMasks = makeLocMasks();

constexpr array<Mask128, 9> makeBoxMasks() {
  array<Mask128, 9> masks{};

  constexpr Mask128 base =
      (Mask128(0x7) << 0) | (Mask128(0x7) << 9) | (Mask128(0x7) << 18);

  for (int i = 0; i < 9; ++i) {
    int shift = (i / 3) * 27 + (i % 3) * 3;
    masks[i] = base << shift;
  }

  return masks;
}

constexpr array<Mask128, 9> makeColMasks() {
  array<Mask128, 9> masks{};

  constexpr Mask128 base =
      (Mask128(1) << 0) | (Mask128(1) << 9) | (Mask128(1) << 18) |
      (Mask128(1) << 27) | (Mask128(1) << 36) | (Mask128(1) << 45) |
      (Mask128(1) << 54) | (Mask128(1) << 63) | (Mask128(1) << 72);

  for (int i = 0; i < 9; ++i) {
    masks[i] = base << i;
  }

  return masks;
}

constexpr array<Mask128, 9> makeRowMasks() {
  array<Mask128, 9> masks{};

  constexpr Mask128 base = 0x1ff;

  for (int i = 0; i < 9; ++i) {
    masks[i] = base << i * 9;
  }

  return masks;
}

constexpr static auto box_masks = makeBoxMasks();
constexpr static auto col_masks = makeColMasks();
constexpr static auto row_masks = makeRowMasks();

constexpr array<Mask128, 81> makeCoverMasks() {
  array<Mask128, 81> masks{};
  for (int loc = 0; loc < 81; loc++) {
    int i = loc / 9;
    int j = loc % 9;
    int box = (j / 3) + (i - i % 3);
    masks[loc] = (box_masks[box] | col_masks[j] | row_masks[i]) ^ locMasks[loc];
  }

  return masks;
}

constexpr static auto cover_masks = makeCoverMasks();

constexpr static Mask128 FULL_BOARD = (Mask128(1) << 81) - 1;

class Solution {
public:
  struct Sudoku {
    Board board;
    Mask128 occupied_mask{};
    int spaces_remaining;
    array<Mask128, 9> arr_masks{};
    bool solvable = true;

    Sudoku(Board &board) : board(board) {
      spaces_remaining = 0;

      array<Mask128, 9> arr_covered{};

      // Find the covered area for each digit
      DEBUG_PRINT("Cover used area...\n");
      for (int loc = 0; loc < 81; loc++) {
        char digit = board[loc];
        if (digit == '.') {
          spaces_remaining++;
          continue;
        }
        occupied_mask |= locMasks[loc];

        // d for digit (0-8) which maps to ('1' - '9')
        int d = digit - '1';
        arr_covered[d] |= cover_masks[loc];
      }

      DEBUG_PRINT("Check initial board...\n");
      for (int loc = 0; loc < 81; loc++) {
        if (locMasks[loc] & ~occupied_mask)
          continue;

        if (arr_covered[board[loc] - '1'] & locMasks[loc]) {
          solvable = false;
        }
      }

      // Mark unoccupied and uncovered squares for every digit
      DEBUG_PRINT("Mark digits...\n");
      for (int d = 0; d < 9; d++) {
        arr_masks[d] = FULL_BOARD & ~(arr_covered[d] | occupied_mask);
      }
    }

    static void printBoard(const Board &b) {
      for (int i = 0; i < 9; i++) {
        if (i == 3 || i == 6)
          printf("------|-------|------\n");
        for (int j = 0; j < 9; j++) {
          if (j == 3 || j == 6)
            printf("| ");
          printf("%c ", b[i * 9 + j]);
        }
        printf("\n");
      }
      printf("\n");
    }

    void printSpacesLeft() {
      printf("\033[0;36mSpaces left: %d\033[0m\n", spaces_remaining);
    }

    void fillSquare(char digit, int loc, Mask128 loc_mask) {
      DEBUG_PRINT("Filling square: (row:%d, col:%d)\n", loc / 9, loc % 9);
      board[loc] = digit;
      occupied_mask |= loc_mask;
      spaces_remaining--;
    }

    void eraseMarks(Mask128 &marked, int loc, Mask128 loc_mask) {
      DEBUG_PRINT("Erasing marks: (row:%d, col:%d)\n", loc / 9, loc % 9);

      // ERASE marks in the same row OR col OR box for this digit
      marked &= ~cover_masks[loc];

      // ERASE marks in the same exact square for all digits
      for (int d = 0; d < 9; d++) {
        arr_masks[d] &= ~loc_mask;
      }
    }

    // function to reuse after marking, d for digit (0-8)
    void fillEraseDigit(char digit, Mask128 &marked) {
      DEBUG_PRINT("\033[0;33mDigit: %c\033[0m\n", digit);

      // Find every mark, must be unique on ANY row/col/box
      for (int loc = 0; loc < 81; ++loc) {
        const Mask128 loc_mask = locMasks[loc];
        if (loc_mask & marked) {
          int i = loc / 9;
          int j = loc % 9;
          int box = (j / 3) + (i - i % 3);
          if ((marked & row_masks[i]) == loc_mask ||
              (marked & col_masks[j]) == loc_mask ||
              (marked & box_masks[box]) == loc_mask) {
            fillSquare(digit, loc, loc_mask);
            eraseMarks(marked, loc, loc_mask);
          }
        }
      }

      // Print out the board before the next digit!
#ifdef SUDOKU_DEBUG
      printBoard(board);
      printSpacesLeft();
#endif
    }

    bool solve() {
      if (!solvable) {
        printf("\033[0;33mInitial board is unsolvable!\033[0m\n");
        return false;
      }

      int prev_spaces_rem = spaces_remaining + 1;

      // For the remaining iterations, fill and erase
      // Always check spacesRemaining to see progress
      while (spaces_remaining > 0 && spaces_remaining < prev_spaces_rem) {
        prev_spaces_rem = spaces_remaining;
        for (int d = 0; d < 9; d++) {
          fillEraseDigit(d + '1', arr_masks[d]);
          if (spaces_remaining <= 0)
            break;
        }
      }

      if (spaces_remaining == 0) {
        return true;
      } else {
        DEBUG_PRINT("Stuck: Commencing recursion\n");
      }

      // --- RECURSIVE SOLUTION IF STUCK ---

      int min_count = 10;
      int min_loc = 0;
      vector<char> best_candidates{};

      // Count how many marks per square, find lowest > 0
      for (int loc = 0; loc < 81; ++loc) {
        if (occupied_mask & locMasks[loc]) {
          continue;
        }

        vector<char> candidates{};

        for (int d = 0; d < 9; ++d) {
          if (arr_masks[d] & locMasks[loc]) {
            candidates.push_back(d + '1');
          }
        }

        int count = candidates.size();

        if (count == 0)
          return false;

        if (count < min_count) {
          min_count = count;
          min_loc = loc;
          best_candidates = candidates;
        }
      }

#ifdef SUDOKU_DEBUG
      int i = min_loc / 9;
      int j = min_loc % 9;
      printf("Row: %d, Col: %d, has %d marks: {", i, j, min_count);
      for (char digit : best_candidates) {
        printf("%c, ", digit);
      }
      printf("}\n");
#endif

      for (char digit : best_candidates) {
        Sudoku test = *this;

        test.fillSquare(digit, min_loc, locMasks[min_loc]);
        test.eraseMarks(test.arr_masks[digit - '1'], min_loc,
                        locMasks[min_loc]);

        if (test.solve()) {
          *this = std::move(test);
          DEBUG_PRINT("\033[0;32mHurrah! Board is solved.\033[0m\n");
          return true;
        }
      }

      DEBUG_PRINT("Stuck: No solution found!");
      return false;
    }
  };

  void solveSudoku(vector<vector<char>> &board) {
    Board arr_char{};
    for (int loc = 0; loc < 81; loc++) {
      arr_char[loc] = board[loc / 9][loc % 9];
    }

    Sudoku sudoku{arr_char};
    if (!sudoku.solvable) {
      printf("\033[0;33mInitial board is unsolvable!\033[0m\n");
    } else {
      sudoku.solve();

      for (int loc = 0; loc < 81; loc++) {
        board[loc / 9][loc % 9] = sudoku.board[loc];
      }

      printf("\033[0;32mFinal answer: \033[0m\n");
      Sudoku::printBoard(sudoku.board);
    }
  }
};

void print9x9(const Mask128 &b) {
  for (int i = 8; i >= 0; i--) {
    if (i == 2 || i == 5)
      printf("------|-------|------\n");
    for (int j = 8; j >= 0; j--) {
      if (j == 2 || j == 5)
        printf("| ");
      if (b >> (i * 9 + j) & Mask128(1)) {
        printf("1 ");
      } else {
        printf("0 ");
      }
    }
    printf("\n");
  }
  printf("\n");
}

int main() {
  vector<vector<char>> test_sudoku = {
      {'5', '3', '.', '.', '7', '.', '.', '.', '.'},
      {'6', '.', '.', '1', '9', '5', '.', '.', '.'},
      {'.', '9', '8', '.', '.', '.', '.', '6', '.'},
      {'8', '.', '.', '.', '6', '.', '.', '.', '3'},
      {'4', '.', '.', '8', '.', '3', '.', '.', '1'},
      {'7', '.', '.', '.', '2', '.', '.', '.', '6'},
      {'.', '6', '.', '.', '.', '.', '2', '8', '.'},
      {'.', '.', '.', '4', '1', '9', '.', '.', '5'},
      {'.', '.', '.', '.', '8', '.', '.', '7', '9'}};
  vector<vector<char>> test_sudoku_2 = {
      {'.', '.', '9', '7', '4', '8', '.', '.', '.'},
      {'7', '.', '.', '.', '.', '.', '.', '.', '.'},
      {'.', '2', '.', '1', '.', '9', '.', '.', '.'},
      {'.', '.', '7', '.', '.', '.', '2', '4', '.'},
      {'.', '6', '4', '.', '1', '.', '5', '9', '.'},
      {'.', '9', '8', '.', '.', '.', '3', '.', '.'},
      {'.', '.', '.', '8', '.', '3', '.', '2', '.'},
      {'.', '.', '.', '.', '.', '.', '.', '.', '6'},
      {'.', '.', '.', '2', '7', '5', '9', '.', '.'}};
  Solution s;
  s.solveSudoku(test_sudoku_2);

  return 0;
}
