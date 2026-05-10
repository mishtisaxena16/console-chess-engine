#include <iostream>
#include <vector>
#include <string>
#include <memory> // For std::unique_ptr
#include <array>
#include <map>
#include <cctype>   // For std::tolower
#include <stdexcept> // For std::runtime_error

// --- Helper Enums and Structs ---

enum class Color { WHITE, BLACK, NONE };
enum class PieceType { KING, QUEEN, ROOK, BISHOP, KNIGHT, PAWN };
enum class GameStatus { ACTIVE, CHECKMATE, STALEMATE };

// Represents a square on the board
struct Square {
    int row;
    int col;

    // Operator for comparing squares (needed for std::find)
    bool operator==(const Square& other) const {
        return row == other.row && col == other.col;
    }
};

// Represents a move from one square to another
struct Move {
    Square from;
    Square to;
    bool isCastling = false;
    bool isEnPassant = false;
    bool isPromotion = false;
};

// --- Forward Declarations ---
class Board;
class Piece;

// --- Step 4: Implement Basic Piece Movement (Base Class) ---

/**
 * @class Piece
 * @brief Abstract base class for all chess pieces.
 *
 * This class defines the common interface for all pieces,
 * including color, type, and the pure virtual function
 * `getPotentialMoves`.
 */
class Piece {
public:
    Color color;
    PieceType type;
    bool hasMoved;

    Piece(Color c, PieceType t) : color(c), type(t), hasMoved(false) {}
    virtual ~Piece() = default; // Virtual destructor for base class

    // Pure virtual functions to be implemented by derived classes
    virtual char getSymbol() const = 0;
    
    /**
     * @brief Gets all *potential* moves for this piece.
     * (Corresponds to user's Step 4)
     * This checks for blocking, but *not* for check.
     */
    virtual std::vector<Square> getPotentialMoves(Square from, const Board& board) const = 0;

protected:
    // Helper to get opponent's color
    Color getOpponentColor() const {
        return (color == Color::WHITE) ? Color::BLACK : Color::WHITE;
    }

    // Helper to check if a square is valid
    bool isValid(int r, int c) const {
        return r >= 0 && r < 8 && c >= 0 && c < 8;
    }
};

// --- Step 1: Represent the Board ---

/**
 * @class Board
 * @brief Represents the 8x8 chessboard.
 *
 * Manages the grid of pieces, initialization, display,
 * and helper functions to get/set pieces.
 */
class Board {
public:
    // An 8x8 grid of smart pointers to Piece objects.
    std::array<std::array<std::unique_ptr<Piece>, 8>, 8> grid;

    Board() = default; // Default constructor
    
    // Non-copyable (due to unique_ptr)
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    /**
     * @brief Gets the piece at a specific square.
     * @return A raw pointer to the piece, or nullptr if empty.
     */
    Piece* getPiece(Square s) const {
        if (!isValid(s)) return nullptr;
        return grid[s.row][s.col].get();
    }

    /**
     * @brief Sets a piece at a specific square (takes ownership).
     */
    void setPiece(Square s, std::unique_ptr<Piece> piece) {
        if (isValid(s)) {
            grid[s.row][s.col] = std::move(piece);
        }
    }

    /**
     * @brief Moves a piece from 'from' to 'to' square.
     * This is a simple move; does not handle captures or special moves.
     * @return The piece that was at the 'to' square (if any).
     */
    std::unique_ptr<Piece> movePiece(Square from, Square to) {
        auto pieceToMove = std::move(grid[from.row][from.col]);
        auto capturedPiece = std::move(grid[to.row][to.col]);
        
        if (pieceToMove) {
            pieceToMove->hasMoved = true;
        }
        
        grid[to.row][to.col] = std::move(pieceToMove);
        return capturedPiece;
    }

    bool isValid(Square s) const {
        return s.row >= 0 && s.row < 8 && s.col >= 0 && s.col < 8;
    }

    /**
     * @brief Displays the board to the console.
     */
    void display() const {
        std::cout << "\n    a b c d e f g h\n";
        std::cout << "  +-----------------+\n";
        for (int r = 0; r < 8; ++r) {
            std::cout << 8 - r << " | ";
            for (int c = 0; c < 8; ++c) {
                Piece* p = grid[r][c].get();
                if (p) {
                    std::cout << p->getSymbol() << " ";
                } else {
                    // Use dots for empty squares
                    std::cout << ". ";
                }
            }
            std::cout << "| " << 8 - r << "\n";
        }
        std::cout << "  +-----------------+\n";
        std::cout << "    a b c d e f g h\n" << std::endl;
    }
};

// --- Step 4 (Continued): Derived Piece Classes ---

// Helper function for sliding pieces (Rook, Bishop, Queen)
void getSlidingMoves(std::vector<Square>& moves, Square from, const Board& board, const std::vector<std::pair<int, int>>& deltas, Color selfColor) {
    Color opponentColor = (selfColor == Color::WHITE) ? Color::BLACK : Color::WHITE;
    for (const auto& delta : deltas) { // Renamed 'auto [dr, dc]' to 'delta'
        int dr = delta.first;          // Added this line to get the first value
        int dc = delta.second;         // Added this line to get the second value
        int r = from.row + dr;
        int c = from.col + dc;
        while (board.isValid({r, c})) {
            Piece* target = board.getPiece({r, c});
            if (!target) {
                // Empty square
                moves.push_back({r, c});
                r += dr;
                c += dc;
            } else if (target->color == opponentColor) {
                // Opponent piece
                moves.push_back({r, c});
                break; // Blocked
            } else {
                // Friendly piece
                break; // Blocked
            }
        }
    }
}

class Pawn : public Piece {
public:
    Pawn(Color c) : Piece(c, PieceType::PAWN) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'P' : 'p'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        int dir = (color == Color::WHITE) ? -1 : 1;
        int startRow = (color == Color::WHITE) ? 6 : 1;

        // 1. Forward 1
        Square s1 = {from.row + dir, from.col};
        if (isValid(s1.row, s1.col) && !board.getPiece(s1)) {
            moves.push_back(s1);
            // 2. Forward 2 (from start)
            Square s2 = {from.row + 2 * dir, from.col};
            if (from.row == startRow && isValid(s2.row, s2.col) && !board.getPiece(s2)) {
                moves.push_back(s2);
            }
        }

        // 3. Diagonal captures
        int captureCols[] = {from.col - 1, from.col + 1};
        for (int c : captureCols) {
            Square cap = {from.row + dir, c};
            if (isValid(cap.row, cap.col)) {
                Piece* target = board.getPiece(cap);
                if (target && target->color == getOpponentColor()) {
                    moves.push_back(cap);
                }
            }
        }
        
        // 4. En Passant (handled in Game::getLegalMoves)
        return moves;
    }
};

class Rook : public Piece {
public:
    Rook(Color c) : Piece(c, PieceType::ROOK) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'R' : 'r'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        getSlidingMoves(moves, from, board, {{0, 1}, {0, -1}, {1, 0}, {-1, 0}}, color);
        return moves;
    }
};

class Knight : public Piece {
public:
    Knight(Color c) : Piece(c, PieceType::KNIGHT) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'N' : 'n'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        const int dr[] = {-2, -2, -1, -1, 1, 1, 2, 2};
        const int dc[] = {-1, 1, -2, 2, -2, 2, -1, 1};

        for (int i = 0; i < 8; ++i) {
            Square to = {from.row + dr[i], from.col + dc[i]};
            if (isValid(to.row, to.col)) {
                Piece* target = board.getPiece(to);
                if (!target || target->color == getOpponentColor()) {
                    moves.push_back(to);
                }
            }
        }
        return moves;
    }
};

class Bishop : public Piece {
public:
    Bishop(Color c) : Piece(c, PieceType::BISHOP) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'B' : 'b'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        getSlidingMoves(moves, from, board, {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}, color);
        return moves;
    }
};

class Queen : public Piece {
public:
    Queen(Color c) : Piece(c, PieceType::QUEEN) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'Q' : 'q'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        // Combine Rook and Bishop logic
        getSlidingMoves(moves, from, board, {{0, 1}, {0, -1}, {1, 0}, {-1, 0}}, color);
        getSlidingMoves(moves, from, board, {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}, color);
        return moves;
    }
};

class King : public Piece {
public:
    King(Color c) : Piece(c, PieceType::KING) {}
    char getSymbol() const override { return (color == Color::WHITE) ? 'K' : 'k'; }

    std::vector<Square> getPotentialMoves(Square from, const Board& board) const override {
        std::vector<Square> moves;
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;
                Square to = {from.row + dr, from.col + dc};
                if (isValid(to.row, to.col)) {
                    Piece* target = board.getPiece(to);
                    if (!target || target->color == getOpponentColor()) {
                        moves.push_back(to);
                    }
                }
            }
        }
        // Castling (handled in Game::getLegalMoves)
        return moves;
    }
};

// --- Helper: Function to create a piece ---
std::unique_ptr<Piece> createPiece(PieceType type, Color color) {
    switch (type) {
        case PieceType::PAWN:   return std::make_unique<Pawn>(color);
        case PieceType::ROOK:   return std::make_unique<Rook>(color);
        case PieceType::KNIGHT: return std::make_unique<Knight>(color);
        case PieceType::BISHOP: return std::make_unique<Bishop>(color);
        case PieceType::QUEEN:  return std::make_unique<Queen>(color);
        case PieceType::KING:   return std::make_unique<King>(color);
    }
    return nullptr; // Should not happen
}


// --- Step 2 & 3: Game State & Game Loop ---

/**
 * @class Game
 * @brief Manages the overall game state and logic.
 *
 * This class contains the main game loop (`run`),
 * the board, player state, and all rule-checking functions
 * (Steps 5, 6, 7, 8).
 */
class Game {
public:
    Board board;
    Color currentPlayer;
    GameStatus gameStatus;

    // --- Step 2: Game State Variables ---
    std::map<Color, Square> kingPositions;
    
    // --- Step 8: Special Rules State ---
    struct CastlingRights {
        bool whiteKingSide = true;
        bool whiteQueenSide = true;
        bool blackKingSide = true;
        bool blackQueenSide = true;
    } castlingRights;
    
    std::vector<Move> moveHistory;

    Game() : currentPlayer(Color::WHITE), gameStatus(GameStatus::ACTIVE) {
        initializeBoard();
    }

    /**
     * @brief Sets up the board to the standard starting position.
     */
    void initializeBoard() {
        // Clear board first
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                board.grid[r][c] = nullptr;
            }
        }

        // Back ranks
        board.setPiece({0, 0}, createPiece(PieceType::ROOK, Color::BLACK));
        board.setPiece({0, 1}, createPiece(PieceType::KNIGHT, Color::BLACK));
        board.setPiece({0, 2}, createPiece(PieceType::BISHOP, Color::BLACK));
        board.setPiece({0, 3}, createPiece(PieceType::QUEEN, Color::BLACK));
        board.setPiece({0, 4}, createPiece(PieceType::KING, Color::BLACK));
        board.setPiece({0, 5}, createPiece(PieceType::BISHOP, Color::BLACK));
        board.setPiece({0, 6}, createPiece(PieceType::KNIGHT, Color::BLACK));
        board.setPiece({0, 7}, createPiece(PieceType::ROOK, Color::BLACK));

        board.setPiece({7, 0}, createPiece(PieceType::ROOK, Color::WHITE));
        board.setPiece({7, 1}, createPiece(PieceType::KNIGHT, Color::WHITE));
        board.setPiece({7, 2}, createPiece(PieceType::BISHOP, Color::WHITE));
        board.setPiece({7, 3}, createPiece(PieceType::QUEEN, Color::WHITE));
        board.setPiece({7, 4}, createPiece(PieceType::KING, Color::WHITE));
        board.setPiece({7, 5}, createPiece(PieceType::BISHOP, Color::WHITE));
        board.setPiece({7, 6}, createPiece(PieceType::KNIGHT, Color::WHITE));
        board.setPiece({7, 7}, createPiece(PieceType::ROOK, Color::WHITE));

        // Pawns
        for (int c = 0; c < 8; ++c) {
            board.setPiece({1, c}, createPiece(PieceType::PAWN, Color::BLACK));
            board.setPiece({6, c}, createPiece(PieceType::PAWN, Color::WHITE));
        }

        // Store king positions
        kingPositions[Color::WHITE] = {7, 4};
        kingPositions[Color::BLACK] = {0, 4};
    }

    /**
     * @brief --- Step 3: The Main "Game Loop" ---
     */
    void run() {
        while (gameStatus == GameStatus::ACTIVE) {
            board.display();
            
            // --- Step 7: Check for Checkmate/Stalemate (at start of turn) ---
            updateGameStatus();
            
            if (gameStatus == GameStatus::CHECKMATE) {
                std::cout << "Checkmate! " << (currentPlayer == Color::WHITE ? "Black" : "White") << " wins!\n";
                break;
            }
            if (gameStatus == GameStatus::STALEMATE) {
                std::cout << "Stalemate! The game is a draw.\n";
                break;
            }

            // Announce turn
            std::cout << (currentPlayer == Color::WHITE ? "White" : "Black") << "'s turn.\n";
            
            // Check if current player is in check
            if (isSquareAttacked(kingPositions[currentPlayer], getOpponentColor(currentPlayer))) {
                std::cout << "You are in check!\n";
            }

            // Ask for move
            Move move;
            bool validMove = false;
            while (!validMove) {
                try {
                    move = promptForMove();
                    // --- Step 5: Implement Move Validation ---
                    if (isMoveLegal(move)) {
                        validMove = true;
                    } else {
                        std::cout << "Illegal move. Try again.\n";
                    }
                } catch (const std::exception& e) {
                    std::cout << "Invalid input: " << e.what() << ". Try again (e.g., 'e2e4').\n";
                }
            }
            
            // If the move is legal:
            // Update the board
            makeMove(move);
            
            // (Game status is checked at the top of the loop)
            
            // Switch the currentPlayer
            switchPlayer();
        }
        // Game over
        board.display();
        std::cout << "Game Over.\n";
    }

private:
    /**
     * @brief Asks the player for a move in algebraic notation (e.g., "e2e4").
     */
    Move promptForMove() {
        std::string input;
        std::cout << "Enter move (e.g., e2e4): ";
        std::cin >> input;
        
        if (input.length() < 4) {
            throw std::runtime_error("Input too short");
        }

        Square from = parseSquare(input.substr(0, 2));
        Square to = parseSquare(input.substr(2, 2));

        return {{from.row, from.col}, {to.row, to.col}};
    }
    
    /**
     * @brief Converts "e2" to {row: 6, col: 4}
     */
    Square parseSquare(const std::string& s) const {
        if (s.length() != 2) throw std::runtime_error("Invalid square format");
        
        int col = std::tolower(s[0]) - 'a';
        int row = 7 - (s[1] - '1'); // '1' is row 7, '8' is row 0
        
        if (col < 0 || col > 7 || row < 0 || row > 7) {
             throw std::runtime_error("Square out of bounds");
        }
        return {row, col};
    }

    /**
     * @brief --- Step 5: Master "Is this move legal?" function ---
     * Checks if a move is in the list of fully legal moves.
     */
    bool isMoveLegal(const Move& move) {
        Piece* p = board.getPiece(move.from);
        if (!p || p->color != currentPlayer) {
            return false; // Not your piece
        }
        
        // Get all *fully* legal moves (Steps 4, 5, 6, 8)
        std::vector<Move> legalMoves = getLegalMoves(move.from);

        // Check if the requested move is in that list
        for (const auto& legalMove : legalMoves) {
            if (legalMove.to == move.to) {
                // Found it. We must use this one in case it has special flags.
                const_cast<Move&>(move) = legalMove; 
                return true;
            }
        }
        
        return false; // Not a valid destination
    }
    
    /**
     * @brief Generates all *fully legal* moves for a piece at 'from'
     * This combines Steps 4, 5, 6, and 8.
     */
    std::vector<Move> getLegalMoves(Square from) {
        std::vector<Move> legalMoves;
        Piece* p = board.getPiece(from);
        if (!p) return legalMoves;
        
        // --- Step 4 ---
        std::vector<Square> potentialMoves = p->getPotentialMoves(from, board);

        // --- Step 8: Add Special Moves ---
        if (p->type == PieceType::PAWN) {
            addEnPassantMoves(potentialMoves, from);
        }
        if (p->type == PieceType::KING) {
            addCastlingMoves(potentialMoves, from);
        }

        // --- Step 6: Filter out moves that cause check ---
        for (const auto& to : potentialMoves) {
            Move move = {from, to};
            
            // Check for special move flags
            if (p->type == PieceType::PAWN && to.col != from.col && !board.getPiece(to)) {
                move.isEnPassant = true;
            }
            if (p->type == PieceType::KING && std::abs(to.col - from.col) == 2) {
                move.isCastling = true;
            }
            
            if (!doesMoveCauseCheck(move)) {
                // Check for promotion
                if (p->type == PieceType::PAWN && (to.row == 0 || to.row == 7)) {
                    move.isPromotion = true;
                }
                legalMoves.push_back(move);
            }
        }
        
        return legalMoves;
    }

    /**
     * @brief --- Step 6: Implement "Check" Detection (Hypothetical) ---
     */
    bool doesMoveCauseCheck(const Move& move) {
        Piece* p = board.getPiece(move.from);
        
        // --- Simulate the move ---
        // 1. Temporarily make the move
        auto pieceToMove = std::move(board.grid[move.from.row][move.from.col]);
        auto capturedPiece = std::move(board.grid[move.to.row][move.to.col]);
        board.grid[move.to.row][move.to.col] = std::move(pieceToMove);

        // 2. Find your King
        Square kingPos = kingPositions[currentPlayer];
        if (p->type == PieceType::KING) {
            kingPos = move.to; // King moved
        }
        
        // 3. See if it's attacked
        bool inCheck = isSquareAttacked(kingPos, getOpponentColor(currentPlayer));
        
        // --- Undo the temporary move ---
        auto movedPiece = std::move(board.grid[move.to.row][move.to.col]);
        board.grid[move.from.row][move.from.col] = std::move(movedPiece);
        board.grid[move.to.row][move.to.col] = std::move(capturedPiece);
        
        return inCheck;
    }

    /**
     * @brief Checks if a *specific square* is attacked by any piece
     * of `attackingColor`.
     */
    bool isSquareAttacked(Square s, Color attackingColor) const {
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                Piece* attacker = board.getPiece({r, c});
                if (attacker && attacker->color == attackingColor) {
                    // Get *potential* moves (Step 4 logic)
                    std::vector<Square> moves = attacker->getPotentialMoves({r, c}, board);
                    for (const auto& move : moves) {
                        if (move == s) {
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    /**
     * @brief --- Step 7: Checkmate and Stalemate ---
     * Generates ALL legal moves for the current player.
     */
    std::vector<Move> generateAllLegalMoves(Color playerColor) {
        std::vector<Move> allMoves;
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                Piece* p = board.getPiece({r, c});
                if (p && p->color == playerColor) {
                    std::vector<Move> moves = getLegalMoves({r, c});
                    allMoves.insert(allMoves.end(), moves.begin(), moves.end());
                }
            }
        }
        return allMoves;
    }

    /**
     * @brief Updates the gameStatus variable based on current board.
     */
    void updateGameStatus() {
        std::vector<Move> allMoves = generateAllLegalMoves(currentPlayer);
        
        if (allMoves.empty()) {
            if (isSquareAttacked(kingPositions[currentPlayer], getOpponentColor(currentPlayer))) {
                gameStatus = GameStatus::CHECKMATE;
            } else {
                gameStatus = GameStatus::STALEMATE;
            }
        } else {
            gameStatus = GameStatus::ACTIVE;
        }
    }

    /**
     * @brief Commits a fully validated move to the board.
     */
    void makeMove(const Move& move) {
        Piece* p = board.getPiece(move.from);
        
        // --- Update King Position ---
        if (p->type == PieceType::KING) {
            kingPositions[currentPlayer] = move.to;
        }
        
        // --- Handle Special Rules (Step 8) ---
        
        // 1. Castling
        if (move.isCastling) {
            // Move king (done below)
            if (move.to.col == 6) { // King-side
                board.movePiece({move.from.row, 7}, {move.from.row, 5});
            } else if (move.to.col == 2) { // Queen-side
                board.movePiece({move.from.row, 0}, {move.from.row, 3});
            }
        }
        
        // 2. En Passant
        if (move.isEnPassant) {
            // The captured pawn is 'behind' the destination
            int capturedPawnRow = move.from.row;
            int capturedPawnCol = move.to.col;
            board.grid[capturedPawnRow][capturedPawnCol] = nullptr;
        }
        
        // --- Make the primary move ---
        auto captured = board.movePiece(move.from, move.to);
        
        // 3. Pawn Promotion
        if (move.isPromotion) {
            handlePromotion(move.to);
        }

        // --- Update Castling Rights ---
        if (p->type == PieceType::KING) {
            if (currentPlayer == Color::WHITE) {
                castlingRights.whiteKingSide = false;
                castlingRights.whiteQueenSide = false;
            } else {
                castlingRights.blackKingSide = false;
                castlingRights.blackQueenSide = false;
            }
        } else if (p->type == PieceType::ROOK) {
            if (currentPlayer == Color::WHITE) {
                if (move.from.row == 7 && move.from.col == 0) castlingRights.whiteQueenSide = false;
                if (move.from.row == 7 && move.from.col == 7) castlingRights.whiteKingSide = false;
            } else {
                if (move.from.row == 0 && move.from.col == 0) castlingRights.blackQueenSide = false;
                if (move.from.row == 0 && move.from.col == 7) castlingRights.blackKingSide = false;
            }
        }
        
        moveHistory.push_back(move);
    }
    
    /**
     * @brief --- Step 8: Add Special Rules (Helpers) ---
     */
    void addEnPassantMoves(std::vector<Square>& moves, Square from) {
        if (moveHistory.empty()) return;
        
        const Move& lastMove = moveHistory.back();
        Piece* p = board.getPiece(from);
        Piece* lastMovedPiece = board.getPiece(lastMove.to); // Get piece at *new* location

        if (lastMovedPiece && lastMovedPiece->type == PieceType::PAWN &&
            std::abs(lastMove.from.row - lastMove.to.row) == 2 && // Last was 2-step
            lastMove.to.row == from.row && // Landed next to us
            std::abs(lastMove.to.col - from.col) == 1) // Horizontally adjacent
        {
            int dir = (p->color == Color::WHITE) ? -1 : 1;
            moves.push_back({from.row + dir, lastMove.to.col});
        }
    }

    void addCastlingMoves(std::vector<Square>& moves, Square from) {
        if (isSquareAttacked(from, getOpponentColor(currentPlayer))) {
            return; // Can't castle out of check
        }

        bool kingSide = (currentPlayer == Color::WHITE) ? castlingRights.whiteKingSide : castlingRights.blackKingSide;
        bool queenSide = (currentPlayer == Color::WHITE) ? castlingRights.whiteQueenSide : castlingRights.blackQueenSide;

        // King-side
        if (kingSide &&
            !board.getPiece({from.row, 5}) && !board.getPiece({from.row, 6}) &&
            !isSquareAttacked({from.row, 5}, getOpponentColor(currentPlayer)) &&
            !isSquareAttacked({from.row, 6}, getOpponentColor(currentPlayer)))
        {
            moves.push_back({from.row, 6});
        }
        
        // Queen-side
        if (queenSide &&
            !board.getPiece({from.row, 1}) && !board.getPiece({from.row, 2}) && !board.getPiece({from.row, 3}) &&
            !isSquareAttacked({from.row, 2}, getOpponentColor(currentPlayer)) &&
            !isSquareAttacked({from.row, 3}, getOpponentColor(currentPlayer)))
        {
            moves.push_back({from.row, 2});
        }
    }
    
    void handlePromotion(Square to) {
        std::cout << "Pawn promotion! Choose (Q, R, B, N): ";
        char choice;
        while (std::cin >> choice) {
            choice = std::toupper(choice);
            if (choice == 'Q') {
                board.setPiece(to, createPiece(PieceType::QUEEN, currentPlayer));
                break;
            } else if (choice == 'R') {
                board.setPiece(to, createPiece(PieceType::ROOK, currentPlayer));
                break;
            } else if (choice == 'B') {
                board.setPiece(to, createPiece(PieceType::BISHOP, currentPlayer));
                break;
            } else if (choice == 'N') {
                board.setPiece(to, createPiece(PieceType::KNIGHT, currentPlayer));
                break;
            } else {
                std::cout << "Invalid choice. (Q, R, B, N): ";
            }
        }
    }


    void switchPlayer() {
        currentPlayer = getOpponentColor(currentPlayer);
    }
    
    Color getOpponentColor(Color c) const {
        return (c == Color::WHITE) ? Color::BLACK : Color::WHITE;
    }
};


// --- Main Function ---

int main() {
    Game game;
    game.run();
    return 0;
}

