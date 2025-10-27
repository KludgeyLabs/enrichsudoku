/******************************************************************************
* Sudoku
* Sudoku is a logic-based number placement puzzle played on a 9×9 grid,
* subdivided into nine 3×3 sub-grids (also called boxes, blocks, or
* regions). The objective is to fill the grid so that each row, each column,
* and each 3×3 sub-grid contains all digits from 1 to 9 exactly once.
*
* Project Requirements:
*
* Requirements:
* 1) Show Instructions: Displays the rules of Sudoku
* 2) Read From File: Board can be read from .txt file
* 3) Display Board: The board is accurately displayed upon request.
* 4) Move: Users are able to change values of empty spaces and user-updated
*    spaces. User numbers are printed in a different color than fixed
*    numbers. Coordinates are accepted as upper case or lower case and in
*    any order (5E 2 == e5 2)
* 5) Possible Numbers: Returns which numbers can be in the chosen square
*    i.e. 1,2,4
* 6) Hint: Suggests coordinates with the fewest number options (random if
*    tied)
* 7) Solve: Recursion is used to find the solution(s). The board is printed
*    dynamically as it solves, showing progress step by step. In the event
*    of multiple solutions, all possible solutions are displayed
* 8) (optional) Generates a Board based on
*    https://www.sudokuoftheday.com/difficulty
* 9) Board current state can be written to a .txt file
*
* Author: Enrich
* Date: 9/4/2025
* Time Spent:
******************************************************************************/
#include <iostream>
#include <string>
#include <limits>
#include <vector>
#include <fstream>
#include <random>
#include <algorithm>
#include <chrono>
#include <thread>
#include <cstdlib>

// The global 9x9 integer array representing the Sudoku board.
// A value of 0 represents an empty cell.
int board[9][9] = {};

// A parallel board to track which numbers are fixed (from a file).
bool fixedBoard[9][9] = {};

// Constants for the board dimensions to avoid using magic numbers.
const int BOARD_SIZE = 9;
const int SUBGRID_SIZE = 3;
const int TOTAL_CELLS = 81;
const int MIN_VALUE = 1;
const int MAX_VALUE = 9;
const int IMPOSSIBLE_COUNT = 10;
const int MAX_RECURSION_DEPTH = 1000;

// Global random engine for consistent randomization
std::mt19937 randomEngine(std::chrono::system_clock::now()
                         .time_since_epoch().count());

// Counter for tracking recursion depth
int recursionDepth = 0;

/******************************************************************************
* getSafeInt() : int
* This function safely gets an integer input from the user, handling
* non-integer inputs and extra characters on the line.
******************************************************************************/
int getSafeInt()
{
    int number = 0;

    while (true)
    {
        std::cin >> number;

        if (std::cin.fail() || std::cin.peek() != '\n')
        {
            std::cout << "Invalid input. Please enter a single whole "
                      << "number: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(),
                           '\n');
        }
        else
        {
            break;
        }
    }
    
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return number;
}

/******************************************************************************
* clearScreen() : void
* Clears the screen using platform-appropriate commands.
******************************************************************************/
void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}

/******************************************************************************
* coordinateToString() : std::string
* Converts row and column indices to coordinate string format like "5E".
******************************************************************************/
std::string coordinateToString(int row, int col)
{
    char letter = 'A' + col;
    return std::to_string(row + 1) + letter;
}

/******************************************************************************
* parseCoordinate() : bool
* Parses a coordinate string in format "5E" or "E5" and extracts row and
* column indices. Returns true if parsing is successful.
******************************************************************************/
bool parseCoordinate(const std::string& coord, int& rowIndex, int& colIndex)
{
    if (coord.length() != 2)
    {
        return false;
    }

    char firstChar = coord[0];
    char secondChar = coord[1];
    int row = -1;
    int col = -1;

    if (isdigit(firstChar) && isalpha(secondChar))
    {
        row = firstChar - '0';
        char upperLetter = toupper(secondChar);

        if (upperLetter < 'A' || upperLetter > 'I')
        {
            return false;
        }

        col = upperLetter - 'A' + 1;
    }
    else if (isalpha(firstChar) && isdigit(secondChar))
    {
        char upperLetter = toupper(firstChar);

        if (upperLetter < 'A' || upperLetter > 'I')
        {
            return false;
        }

        col = upperLetter - 'A' + 1;
        row = secondChar - '0';
    }
    else
    {
        return false;
    }

    if (row < MIN_VALUE || row > MAX_VALUE || col < MIN_VALUE ||
        col > MAX_VALUE)
    {
        return false;
    }

    rowIndex = row - 1;
    colIndex = col - 1;
    return true;
}

/******************************************************************************
* getCoordinates() : bool
* Prompts user for row and column, validates them, and returns 0-based
* indices through reference parameters.
******************************************************************************/
bool getCoordinates(int& rowIndex, int& colIndex)
{
    std::string coordinate;

    std::cout << "Which square? (e.g., 5E or E5): ";
    std::cin >> coordinate;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (!parseCoordinate(coordinate, rowIndex, colIndex))
    {
        std::cout << "Error: Invalid coordinates. Use format like 5E or "
                  << "E5 (rows 1-9, columns A-I).\n\n";
        return false;
    }

    return true;
}

/******************************************************************************
* confirmAction() : bool
* Prompts the user with a message to confirm an action with 'y' or 'n'.
******************************************************************************/
bool confirmAction(const std::string& prompt)
{
    char userChoice;

    std::cout << prompt << " (y/n): ";
    std::cin >> userChoice;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    return tolower(userChoice) == 'y';
}

/******************************************************************************
* showInstructions() : void
* Displays the rules and objective of the game Sudoku to the user.
******************************************************************************/
void showInstructions()
{
    std::cout << "\nSudoku is a logic-based number placement puzzle. "
              << "The objective is to\nfill a 9x9 grid so that each column, "
              << "each row, and each of the nine\n3x3 sub-grids contain all "
              << "of the digits from 1 to 9 exactly once.\n\n"
              << "Commands:\n"
              << "- Enter moves as: 5E 2 (row-column value)\n"
              << "- Use 0 to clear a cell (e.g., 5E 0)\n\n";
}

/******************************************************************************
* isValidMove() : bool
* Checks if placing a value in a specific cell is a valid Sudoku move.
******************************************************************************/
bool isValidMove(int row, int col, int val)
{
    for (int checkCol = 0; checkCol < BOARD_SIZE; ++checkCol)
    {
        if (board[row][checkCol] == val)
        {
            return false;
        }
    }

    for (int checkRow = 0; checkRow < BOARD_SIZE; ++checkRow)
    {
        if (board[checkRow][col] == val)
        {
            return false;
        }
    }

    int subgridRow = row / SUBGRID_SIZE;
    int subgridCol = col / SUBGRID_SIZE;

    for (int checkRow = subgridRow * SUBGRID_SIZE;
         checkRow < subgridRow * SUBGRID_SIZE + SUBGRID_SIZE; ++checkRow)
    {
        for (int checkCol = subgridCol * SUBGRID_SIZE;
             checkCol < subgridCol * SUBGRID_SIZE + SUBGRID_SIZE; ++checkCol)
        {
            if (board[checkRow][checkCol] == val)
            {
                return false;
            }
        }
    }

    return true;
}

/******************************************************************************
* isBoardComplete() : bool
* Checks if the board is completely filled with valid numbers and that the
* solution is correct with no conflicts.
******************************************************************************/
bool isBoardComplete()
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                return false;
            }
        }
    }
    
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            int val = board[row][col];
            board[row][col] = 0;
            
            bool valid = true;
            
            for (int checkCol = 0; checkCol < BOARD_SIZE; ++checkCol)
            {
                if (board[row][checkCol] == val)
                {
                    valid = false;
                    break;
                }
            }
            
            if (valid)
            {
                for (int checkRow = 0; checkRow < BOARD_SIZE; ++checkRow)
                {
                    if (board[checkRow][col] == val)
                    {
                        valid = false;
                        break;
                    }
                }
            }
            
            if (valid)
            {
                int subgridRow = row / SUBGRID_SIZE;
                int subgridCol = col / SUBGRID_SIZE;
                
                for (int r = subgridRow * SUBGRID_SIZE;
                     r < subgridRow * SUBGRID_SIZE + SUBGRID_SIZE; ++r)
                {
                    for (int c = subgridCol * SUBGRID_SIZE;
                         c < subgridCol * SUBGRID_SIZE + SUBGRID_SIZE; ++c)
                    {
                        if (board[r][c] == val)
                        {
                            valid = false;
                            break;
                        }
                    }
                    if (!valid) break;
                }
            }
            
            board[row][col] = val;
            
            if (!valid)
            {
                return false;
            }
        }
    }
    
    return true;
}

/******************************************************************************
* displayBoard() : void
* Displays the current state of the Sudoku board in a formatted 9x9 grid.
******************************************************************************/
void displayBoard()
{
    std::cout << "\n    A B C   D E F   G H I\n";

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        if (row % SUBGRID_SIZE == 0)
        {
            std::cout << "  +-------+-------+-------+\n";
        }

        std::cout << row + 1 << " | ";

        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                std::cout << " ";
            }
            else
            {
                std::cout << board[row][col];
            }

            if ((col + 1) % SUBGRID_SIZE == 0)
            {
                std::cout << " | ";
            }
            else
            {
                std::cout << " ";
            }
        }

        std::cout << "\n";
    }

    std::cout << "  +-------+-------+-------+\n";

    if (isBoardComplete())
    {
        std::cout << "\n*** CONGRATULATIONS! You solved the puzzle! ***\n";
    }

    std::cout << "\n";
}

/******************************************************************************
* makeMove() : void
* Allows the user to place or change a number on the board if it's not fixed.
* Accepts input in format "5E 2" or "E5 2" where coordinate and value are
* entered in a single statement.
******************************************************************************/
void makeMove()
{
    int rowIndex = 0;
    int colIndex = 0;
    int value = 0;
    std::string coordinate;

    std::cout << "Enter move (e.g., 5E 2 or E5 2): ";
    std::cin >> coordinate;

    if (!parseCoordinate(coordinate, rowIndex, colIndex))
    {
        std::cout << "Error: Invalid coordinates. Use format like 5E or "
                  << "E5 (rows 1-9, columns A-I).\n\n";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }

    if (!(std::cin >> value))
    {
        std::cout << "Error: Invalid value. Please enter a number.\n\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (fixedBoard[rowIndex][colIndex])
    {
        std::cout << "Error: You cannot change a pre-generated number.\n\n";
        return;
    }

    if (value < 0 || value > MAX_VALUE)
    {
        std::cout << "Error: Invalid value. It must be between 0-9.\n\n";
        return;
    }

    if (value == 0)
    {
        board[rowIndex][colIndex] = 0;
        std::cout << "Cell " << coordinateToString(rowIndex, colIndex)
                  << " cleared successfully.\n\n";
        displayBoard();
        return;
    }

    int originalValue = board[rowIndex][colIndex];
    board[rowIndex][colIndex] = 0;

    if (isValidMove(rowIndex, colIndex, value))
    {
        board[rowIndex][colIndex] = value;
        std::cout << "Move successful. Cell "
                  << coordinateToString(rowIndex, colIndex)
                  << " set to " << value << ".\n\n";
        displayBoard();
    }
    else
    {
        board[rowIndex][colIndex] = originalValue;
        std::cout << "Error: Invalid move. The value " << value
                  << " creates a conflict.\n\n";
    }
}

/******************************************************************************
* sanitizeFilename() : std::string
* Removes potentially dangerous characters from filename.
******************************************************************************/
std::string sanitizeFilename(const std::string& filename)
{
    std::string sanitized;

    for (char ch : filename)
    {
        if (isalnum(ch) || ch == '_' || ch == '-')
        {
            sanitized += ch;
        }
    }

    return sanitized;
}

/******************************************************************************
* readFromFile() : void
* Reads a board state from a file and marks the initial numbers as fixed.
* Clears the existing board before reading.
******************************************************************************/
void readFromFile(int board[9][9], bool fixedBoard[9][9])
{
    std::string filename;

    std::cout << "What is the name of the file you would like to read? ";
    std::getline(std::cin, filename);

    filename = sanitizeFilename(filename);

    if (filename.empty())
    {
        std::cerr << "Error: Invalid filename.\n";
        return;
    }

    std::ifstream inputFile(filename + ".txt");

    if (!inputFile.is_open())
    {
        std::cerr << "Error: Could not open the file " << filename
                  << ".txt" << std::endl;
        return;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            board[row][col] = 0;
            fixedBoard[row][col] = false;
        }
    }

    char character;
    int cellsRead = 0;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (!(inputFile >> character))
            {
                std::cerr << "Error: File contains too few values. Expected "
                          << TOTAL_CELLS << ", got " << cellsRead
                          << ".\n";
                inputFile.close();
                return;
            }

            if (character >= '1' && character <= '9')
            {
                board[row][col] = character - '0';
                fixedBoard[row][col] = true;
            }
            else if (character == '.' || character == '0')
            {
                board[row][col] = 0;
                fixedBoard[row][col] = false;
            }
            else
            {
                std::cerr << "Error: Invalid character '" << character
                          << "' in file at position " << cellsRead + 1
                          << ".\n";
                inputFile.close();
                return;
            }

            cellsRead++;
        }
    }

    if (inputFile >> character)
    {
        std::cerr << "Warning: File contains extra data after "
                  << TOTAL_CELLS << " values.\n";
    }

    inputFile.close();
    std::cout << "Board successfully read from " << filename << ".txt\n";
    displayBoard();
}

/******************************************************************************
* showPossibleNumbers() : void
* Displays all valid numbers for a user-selected cell.
******************************************************************************/
void showPossibleNumbers()
{
    int rowIndex = 0;
    int colIndex = 0;

    if (!getCoordinates(rowIndex, colIndex))
    {
        return;
    }

    if (board[rowIndex][colIndex] != 0)
    {
        std::cout << "Cell " << coordinateToString(rowIndex, colIndex)
                  << " is already filled with " << board[rowIndex][colIndex]
                  << ".\n\n";
        return;
    }

    std::cout << "Possible numbers for cell "
              << coordinateToString(rowIndex, colIndex) << " are: ";
    std::vector<int> validNums;

    for (int val = MIN_VALUE; val <= MAX_VALUE; ++val)
    {
        if (isValidMove(rowIndex, colIndex, val))
        {
            validNums.push_back(val);
        }
    }

    if (validNums.empty())
    {
        std::cout << "None. This cell is impossible to fill based on the "
                  << "current board.\n\n";
    }
    else
    {
        for (size_t index = 0; index < validNums.size(); ++index)
        {
            std::cout << validNums[index]
                      << (index == validNums.size() - 1 ? "" : ", ");
        }
        std::cout << "\n\n";
    }
}

/******************************************************************************
* getHint() : void
* Suggests coordinates with the fewest number of possible options.
******************************************************************************/
void getHint()
{
    struct Hint
    {
        int row;
        int col;
        int count;
    };

    std::vector<Hint> possibleHints;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                int count = 0;

                for (int num = MIN_VALUE; num <= MAX_VALUE; ++num)
                {
                    if (isValidMove(row, col, num))
                    {
                        count++;
                    }
                }

                if (count > 0)
                {
                    possibleHints.push_back({ row, col, count });
                }
            }
        }
    }

    if (possibleHints.empty())
    {
        std::cout << "No hints available. The board is either full or "
                  << "unsolvable.\n\n";
        return;
    }

    int minCount = IMPOSSIBLE_COUNT;

    for (const auto& hint : possibleHints)
    {
        if (hint.count < minCount)
        {
            minCount = hint.count;
        }
    }

    std::vector<Hint> bestHints;

    for (const auto& hint : possibleHints)
    {
        if (hint.count == minCount)
        {
            bestHints.push_back(hint);
        }
    }

    std::uniform_int_distribution<int> dist(0, bestHints.size() - 1);
    int randomIndex = dist(randomEngine);
    Hint chosenHint = bestHints[randomIndex];

    std::cout << "Hint: Try cell "
              << coordinateToString(chosenHint.row, chosenHint.col) << ".\n";
    std::cout << "It has the fewest possible options (" << chosenHint.count
              << " option" << (chosenHint.count == 1 ? "" : "s") << ").\n\n";
}

/******************************************************************************
* solveBoardRecursiveWithDisplay() : bool
* Uses recursion and backtracking to solve the current Sudoku puzzle.
* Displays progress dynamically as it solves.
******************************************************************************/
bool solveBoardRecursiveWithDisplay(bool showProgress, int& stepCounter)
{
    recursionDepth++;

    if (recursionDepth > MAX_RECURSION_DEPTH)
    {
        recursionDepth--;
        return false;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                for (int num = MIN_VALUE; num <= MAX_VALUE; ++num)
                {
                    if (isValidMove(row, col, num))
                    {
                        board[row][col] = num;
                        stepCounter++;

                        if (showProgress && stepCounter % 10 == 0)
                        {
                            clearScreen();
                            std::cout << "Solving... Step " << stepCounter
                                      << "\n    A B C   D E F   G H I\n";

                            for (int r = 0; r < BOARD_SIZE; ++r)
                            {
                                if (r % SUBGRID_SIZE == 0)
                                {
                                    std::cout << "  +-------+-------+-------"
                                              << "+\n";
                                }

                                std::cout << r + 1 << " | ";

                                for (int c = 0; c < BOARD_SIZE; ++c)
                                {
                                    if (board[r][c] == 0)
                                    {
                                        std::cout << " ";
                                    }
                                    else
                                    {
                                        std::cout << board[r][c];
                                    }

                                    if ((c + 1) % SUBGRID_SIZE == 0)
                                    {
                                        std::cout << " | ";
                                    }
                                    else
                                    {
                                        std::cout << " ";
                                    }
                                }

                                std::cout << "\n";
                            }

                            std::cout << "  +-------+-------+-------+\n";
                            std::cout.flush();
                        }

                        if (solveBoardRecursiveWithDisplay(showProgress,
                                                           stepCounter))
                        {
                            recursionDepth--;
                            return true;
                        }

                        board[row][col] = 0;
                    }
                }

                recursionDepth--;
                return false;
            }
        }
    }

    recursionDepth--;
    return true;
}

/******************************************************************************
* findAllSolutions() : void
* Recursively finds and displays all possible solutions for the board.
******************************************************************************/
void findAllSolutions(int& solutionCount)
{
    if (solutionCount >= 10)
    {
        return;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                for (int num = MIN_VALUE; num <= MAX_VALUE; ++num)
                {
                    if (isValidMove(row, col, num))
                    {
                        board[row][col] = num;
                        findAllSolutions(solutionCount);
                        board[row][col] = 0;
                    }
                }

                return;
            }
        }
    }

    solutionCount++;

    if (solutionCount <= 10)
    {
        std::cout << "\n--- Solution #" << solutionCount << " ---\n";

        for (int row = 0; row < BOARD_SIZE; ++row)
        {
            for (int col = 0; col < BOARD_SIZE; ++col)
            {
                std::cout << board[row][col] << " ";
            }
            std::cout << "\n";
        }
    }
}

/******************************************************************************
* solveBoard() : void
* Wrapper function to solve the board and display results.
******************************************************************************/
void solveBoard()
{
    if (!confirmAction("Are you sure you want to solve the board?"))
    {
        return;
    }

    int boardCopy[9][9];

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            boardCopy[row][col] = board[row][col];
        }
    }

    std::cout << "\nChecking for multiple solutions...\n";
    int solutionCount = 0;
    findAllSolutions(solutionCount);

    if (solutionCount == 0)
    {
        std::cout << "\nNo solution found for the current board.\n\n";
        return;
    }

    if (solutionCount > 1)
    {
        std::cout << "\nFound " << solutionCount
                  << (solutionCount >= 10 ? "+ " : " ")
                  << "solutions (shown above).\n";

        if (!confirmAction("Apply the first solution to the board?"))
        {
            return;
        }
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            boardCopy[row][col] = board[row][col];
        }
    }

    recursionDepth = 0;
    int stepCounter = 0;

    std::cout << "\nSolving...\n";

    if (solveBoardRecursiveWithDisplay(true, stepCounter))
    {
        for (int row = 0; row < BOARD_SIZE; ++row)
        {
            for (int col = 0; col < BOARD_SIZE; ++col)
            {
                board[row][col] = boardCopy[row][col];
            }
        }

        std::cout << "\nBoard solved in " << stepCounter << " steps!\n";
        displayBoard();
    }
    else
    {
        std::cout << "\nSolving process interrupted or failed.\n\n";
    }
}

/******************************************************************************
* countSolutions() : void
* Recursively counts the number of solutions for a given board state.
******************************************************************************/
void countSolutions(int& solutionCount)
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                for (int num = MIN_VALUE; num <= MAX_VALUE; ++num)
                {
                    if (isValidMove(row, col, num))
                    {
                        board[row][col] = num;
                        countSolutions(solutionCount);

                        if (solutionCount > 1)
                        {
                            board[row][col] = 0;
                            return;
                        }
                    }
                }

                board[row][col] = 0;
                return;
            }
        }
    }

    solutionCount++;
}

/******************************************************************************
* fillBoardRandomly() : bool
* Fills the board with random valid numbers using backtracking.
******************************************************************************/
bool fillBoardRandomly()
{
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                std::vector<int> numbers = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
                std::shuffle(numbers.begin(), numbers.end(), randomEngine);

                for (int num : numbers)
                {
                    if (isValidMove(row, col, num))
                    {
                        board[row][col] = num;

                        if (fillBoardRandomly())
                        {
                            return true;
                        }

                        board[row][col] = 0;
                    }
                }

                return false;
            }
        }
    }

    return true;
}

/******************************************************************************
* generateBoard() : void
* Generates a new board with a unique solution based on user-selected
* difficulty.
******************************************************************************/
void generateBoard()
{
    if (!confirmAction("This will erase the current board. Continue?"))
    {
        return;
    }

    std::cout << "\nSelect a difficulty:\n"
              << "1. Really Easy (45 clues)\n"
              << "2. Easy (36 clues)\n"
              << "3. Standard (32 clues)\n"
              << "4. Medium (28 clues)\n"
              << "5. Hard (24 clues)\n"
              << "6. Diabolical (20 clues)\n"
              << "Enter your choice: ";
    int choice = getSafeInt();

    int clues;

    switch (choice)
    {
        case 1:
            clues = 45;
            break;
        case 2:
            clues = 36;
            break;
        case 3:
            clues = 32;
            break;
        case 4:
            clues = 28;
            break;
        case 5:
            clues = 24;
            break;
        case 6:
            clues = 20;
            break;
        default:
            std::cout << "Invalid choice. Defaulting to Standard.\n";
            clues = 32;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            board[row][col] = 0;
            fixedBoard[row][col] = false;
        }
    }

    std::cout << "Generating puzzle... This may take a moment.\n";

    if (!fillBoardRandomly())
    {
        std::cout << "Error: Failed to generate a valid board.\n";
        return;
    }

    std::vector<int> cells(TOTAL_CELLS);

    for (int index = 0; index < TOTAL_CELLS; ++index)
    {
        cells[index] = index;
    }

    std::shuffle(cells.begin(), cells.end(), randomEngine);

    int cellsToRemove = TOTAL_CELLS - clues;
    int removedCount = 0;
    int attempts = 0;
    const int MAX_ATTEMPTS = TOTAL_CELLS * 2;

    for (int cellIndex : cells)
    {
        if (removedCount >= cellsToRemove || attempts >= MAX_ATTEMPTS)
        {
            break;
        }

        attempts++;
        int row = cellIndex / BOARD_SIZE;
        int col = cellIndex % BOARD_SIZE;

        int temp = board[row][col];
        board[row][col] = 0;

        int solutions = 0;
        countSolutions(solutions);

        if (solutions != 1)
        {
            board[row][col] = temp;
        }
        else
        {
            removedCount++;
        }
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] != 0)
            {
                fixedBoard[row][col] = true;
            }
        }
    }

    std::cout << "New board generated with " << (TOTAL_CELLS - removedCount)
              << " clues!\n";
    displayBoard();
}

/******************************************************************************
* saveToFile() : void
* Saves the current board state to a user-specified file.
******************************************************************************/
void saveToFile(const int board[9][9])
{
    if (!confirmAction("Are you sure you want to save the current board?"))
    {
        return;
    }

    std::string filename;

    std::cout << "What file would you like to save to? ";
    std::getline(std::cin, filename);

    filename = sanitizeFilename(filename);

    if (filename.empty())
    {
        std::cerr << "Error: Invalid filename.\n";
        return;
    }

    std::ofstream outputFile(filename + ".txt");

    if (!outputFile.is_open())
    {
        std::cerr << "Error: Could not open the file " << filename
                  << std::endl;
        return;
    }

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            if (board[row][col] == 0)
            {
                outputFile << ".";
            }
            else
            {
                outputFile << board[row][col];
            }

            if (col < BOARD_SIZE - 1)
            {
                outputFile << " ";
            }
        }

        outputFile << std::endl;
    }

    outputFile.close();
    std::cout << "Board successfully written to " << filename << ".txt\n\n";
}

/******************************************************************************
* displayMenu() : void
* Displays the main menu options to the user.
******************************************************************************/
void displayMenu()
{
    std::cout << "Menu:\n"
              << "?\tShow Instructions\n"
              << "d\tDisplay Board\n"
              << "m\tMake a Move\n"
              << "r\tRead From File\n"
              << "p\tShow Possible Numbers\n"
              << "h\tGet a Hint\n"
              << "s\tSolve Board\n"
              << "g\tGenerate New Board\n"
              << "x\tSave to File\n"
              << "q\tQuit\n"
              << "Enter your choice: ";
}

/******************************************************************************
* main() : int
* The main entry point for the program. Contains the primary game loop.
******************************************************************************/
int main()
{
    char userChoice;
    bool isRunning = true;

    std::cout << R"(
   _____               _       _
  / ____|             | |     | |
 | (___  _   _ ___  __| | ___ | | ___   _
  \___ \| | | / __|/ _` |/ _ \| |/ / | | |
  ____) | |_| \__ \ (_| | (_) |   <| |_| |
 |_____/ \__,_|___/\__,_|\___/|_|\_\\__,_|
)" << '\n';

    std::cout << "Welcome to Sudoku! Type '?' for instructions.\n\n";

    while (isRunning)
    {
        displayMenu();
        std::cin >> userChoice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (tolower(userChoice))
        {
            case '?':
                showInstructions();
                break;
            case 'd':
                displayBoard();
                break;
            case 'm':
                makeMove();
                break;
            case 'r':
                readFromFile(board, fixedBoard);
                break;
            case 'p':
                showPossibleNumbers();
                break;
            case 'h':
                getHint();
                break;
            case 's':
                solveBoard();
                break;
            case 'g':
                generateBoard();
                break;
            case 'x':
                saveToFile(board);
                break;
            case 'q':
                if (confirmAction("Are you sure you want to quit?"))
                {
                    isRunning = false;
                    std::cout << "Thanks for playing! Bye Bye! "
                              << "(in mario voice)\n";
                }
                break;
            default:
                std::cout << "Error: Invalid option. Please try again.\n\n";
                break;
        }
    }

    return 0;
}
