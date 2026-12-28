#include <array>
#include <bitset>
#include <cstdio>
#include <set>
#include <vector>

#ifdef SUDOKU_DEBUG
#define DEBUG_PRINT(...) std::printf(__VA_ARGS__)
#else
#define DEBUG_PRINT(...) ((void)0)
#endif

using namespace std;
using Board = vector<vector<char>>;

class Solution {
public:
  // This represents all rows, columns, and boxes that are "covered" for a
  // single digit. It is used for placing digit marks, and then never used
  // again.
  struct CoveredArea {
    bitset<9> rows{}, cols{}, boxes{};
  };

  // This represents the row/col/box of a square marked by a digit. 'i' is the
  // row, 'j' is the column, and 'box' is the 0-8 index of the 3x3 box.
  struct MarkedSquare {
    int i{}, j{}, box{};

    // For set, no two marks will share the same (i, j)
    bool operator<(const MarkedSquare other) const {
      return i < other.i || (i == other.i && j < other.j);
    }

    // For checking marks to delete
    bool isSameArea(const MarkedSquare other) const {
      return i == other.i || j == other.j || box == other.box;
    }
  };

  // A running total of how many marks are in each i/j/box for a digit. Mainly
  // needed for isUnique(), which detects if the marked square is alone on ANY
  // i/j/box. This is a better alternative to, say, re-counting every time a
  // square is filled.
  struct DigitMarkTotals {
    int i_marks[9]{};
    int j_marks[9]{};
    int box_marks[9]{};

    // Row OR Column OR Box is unique
    bool isUnique(const MarkedSquare sq) {
      return i_marks[sq.i] == 1 || j_marks[sq.j] == 1 || box_marks[sq.box] == 1;
    }

    void add(int i, int j, int box) {
      i_marks[i]++;
      j_marks[j]++;
      box_marks[box]++;
    }

    void subtract(int i, int j, int box) {
      i_marks[i]--;
      j_marks[j]--;
      box_marks[box]--;
    }
  };

  // Each digit gets a set of marked squares, which can be searched at O(log n)
  // time with our '<' operator
  using DigitMarkSet = set<MarkedSquare>;

  struct Sudoku {
    Board board;
    int spaces_remaining;
    array<DigitMarkSet, 9> arr_marked{};
    array<DigitMarkTotals, 9> arr_mark_totals{};

    Sudoku(Board &board) : board(board) {
      DEBUG_PRINT("\033[0;36m---Sudoku Initialization---\033[0m\n");
      spaces_remaining = 0;
      for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
          if (board[i][j] == '.')
            spaces_remaining++;
        }
      }

      array<CoveredArea, 9> arr_covered{};

      // Find the covered area for each digit
      DEBUG_PRINT("Cover used area...\n");
      for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
          char digit = board[i][j];
          if (digit == '.')
            continue;

          // Every sudoku board has 9 3x3 boxes, (0-8)
          int box = (j / 3) + (i - i % 3);

          // d for digit (0-8) which maps to ('1' - '9')
          int d = digit - '1';
          arr_covered[d].rows.set(i);
          arr_covered[d].cols.set(j);
          arr_covered[d].boxes.set(box);
        }
      }

      // Mark unoccupied and uncovered squares for every digit
      for (int d = 0; d < 9; d++) {
        CoveredArea area = arr_covered[d];

        // Total marks in each row/col/box
        DigitMarkSet &digit_marks = arr_marked[d];
        DigitMarkTotals &mark_totals = arr_mark_totals[d];

        // Mark squares that are uncovered and unoccupied
        DEBUG_PRINT("Marking digit: %c\n", d + '1');
        for (int i = 0; i < 9; i++) {
          if (area.rows[i])
            continue;
          for (int j = 0; j < 9; j++) {
            if (area.cols[j])
              continue;
            if (board[i][j] != '.')
              continue;
            int box = (j / 3) + (i - i % 3);
            if (area.boxes[box])
              continue;

            digit_marks.insert({i, j, box});
            mark_totals.add(i, j, box);
          }
        }
      }
    }

    void fillSquare(MarkedSquare sq, char digit) {
      DEBUG_PRINT("Filling square: {i:%d, j:%d}\n", sq.i, sq.j);
      board[sq.i][sq.j] = digit;
      spaces_remaining--;
    }

    static void printBoard(const Board &b) {
      for (int i = 0; i < 9; i++) {
        if (i == 3 || i == 6)
          printf("------|-------|------\n");
        for (int j = 0; j < 9; j++) {
          if (j == 3 || j == 6)
            printf("| ");
          printf("%c ", b[i][j]);
        }
        printf("\n");
      }
      printf("\n");
    }

    void printSpacesLeft() {
      DEBUG_PRINT("\033[0;36mSpaces left: %d\033[0m\n", spaces_remaining);
    }

    void eraseMarks(MarkedSquare sq, DigitMarkSet &digit_marks,
                    DigitMarkTotals &mark_totals) {
      DEBUG_PRINT("Erasing marks: (row:%d, col:%d, box:%d)\n", sq.i, sq.j,
                  sq.box);

      // ERASE marks in the same row OR col OR box for this digit
      // Iterator must move to the next element if the current one is deleted
      for (auto it = digit_marks.begin(); it != digit_marks.end();) {
        if (sq.isSameArea(*it)) {
          mark_totals.subtract(it->i, it->j, it->box);
          it = digit_marks.erase(it);
        } else {
          ++it;
        }
      }

      // ERASE marks in the same exact square for all digits
      // d for digit (0-8) which maps to ('1' - '9')
      for (int d = 0; d < 9; d++) {
        DigitMarkSet &digit_marks = arr_marked[d];
        auto it = digit_marks.find(sq);

        if (it != digit_marks.end()) {
          arr_mark_totals[d].subtract(it->i, it->j, it->box);
          it = digit_marks.erase(it);
        }
      }
    }

    // function to reuse after marking, d for digit (0-8)
    void fillEraseDigit(char digit, DigitMarkSet &digit_marks,
                        DigitMarkTotals &mark_totals) {
      DEBUG_PRINT("\033[0;33mDigit: %c\033[0m\n", digit);
      // Find unique marks until none can be found (for this digit)
      bool found = true;
      while (found) {
        found = false;

        // Don't use &sq. The originals can be erased mid-execution
        for (const MarkedSquare sq : digit_marks) {
          // must be a unique mark on any i/j/box
          if (mark_totals.isUnique(sq)) {
            fillSquare(sq, digit);
            eraseMarks(sq, digit_marks, mark_totals);

            // Keeps us in the while loop, but breaks the for loop
            // We must iterate through valid, non-erased marks
            found = true;
            break;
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
      int prev_spaces_rem = spaces_remaining + 1;

      // For the remaining iterations, fill and erase
      // Always check spacesRemaining to see progress
      while (spaces_remaining > 0 && spaces_remaining < prev_spaces_rem) {
        prev_spaces_rem = spaces_remaining;
        // d for digit (0-8) which maps to ('1' - '9')
        for (int d = 0; d < 9; d++) {
          // Total marks in each row/col/box
          fillEraseDigit(d + '1', arr_marked[d], arr_mark_totals[d]);
          if (spaces_remaining <= 0)
            break;
        }
      }

      if (spaces_remaining == 0) {
        return 1;
      } else {
        DEBUG_PRINT("Stuck: Commencing recursion\n");
      }

      // --- RECURSIVE SOLUTION IF STUCK ---

      // A list of marks per square
      array<array<vector<char>, 9>, 9> board_marks{};

      // Get every MarkedSquare in every DigitMarkSet, push it
      for (int d = 0; d < 9; d++) {
        for (const MarkedSquare sq : arr_marked[d]) {
          board_marks[sq.i][sq.j].push_back(d + '1');
        }
      }

      int min_mark = 10;
      int i = 0;
      int j = 0;

      // Count how many marks per square, find lowest > 0
      for (int row = 0; row < 9; row++) {
        for (int col = 0; col < 9; col++) {
          int count = board_marks[row][col].size();
          if (count == 0 && board[row][col] == '.') {
            DEBUG_PRINT("Stuck: No marks on empty square!\n");
            return 0;
          } else if (count != 0 && count < min_mark) {
            min_mark = count;
            i = row;
            j = col;
          }
        }
      }

      // A list of sudoku boards to use as a "test"
      vector<Sudoku> test_sudoku{};
      test_sudoku.reserve(min_mark);

#ifdef SUDOKU_DEBUG
      printf("Row: %d, Col: %d, has %d marks: {", i, j, min_mark);
      for (char digit : board_marks[i][j]) {
        printf("%c, ", digit);
      }
      printf("}\n");
#endif

      for (char digit : board_marks[i][j]) {
        Sudoku test = *this;
        int box = (j / 3) + (i - i % 3);
        MarkedSquare sq{i, j, box};

        test.fillSquare(sq, digit);
        test.eraseMarks(sq, test.arr_marked[digit - '1'],
                        test.arr_mark_totals[digit - '1']);

        if (test.solve()) {
          *this = std::move(test);
          DEBUG_PRINT("\033[0;32mHurrah! Board is solved.\033[0m\n");
          return 1;
        }
      }

      DEBUG_PRINT("Stuck: No solution found!");
      return 0;
    }
  };

  void solveSudoku(Board &board) {
    Sudoku sudoku{board};
    sudoku.solve();
    board = sudoku.board;

    printf("\n\033[0;32mFinal answer: \033[0m\n");
    sudoku.printBoard(board);
  }
};

int main() {
  Board test_sudoku = {{'5', '3', '.', '.', '7', '.', '.', '.', '.'},
                       {'6', '.', '.', '1', '9', '5', '.', '.', '.'},
                       {'.', '9', '8', '.', '.', '.', '.', '6', '.'},
                       {'8', '.', '.', '.', '6', '.', '.', '.', '3'},
                       {'4', '.', '.', '8', '.', '3', '.', '.', '1'},
                       {'7', '.', '.', '.', '2', '.', '.', '.', '6'},
                       {'.', '6', '.', '.', '.', '.', '2', '8', '.'},
                       {'.', '.', '.', '4', '1', '9', '.', '.', '5'},
                       {'.', '.', '.', '.', '8', '.', '.', '7', '9'}};
  Board test_sudoku_2 = {{'.', '.', '9', '7', '4', '8', '.', '.', '.'},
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
