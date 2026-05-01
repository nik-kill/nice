#include <algorithm>
#include <array>
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace nice {

constexpr int INF = 1000000;
constexpr const char *START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

enum Piece {
    EMPTY = 0,
    WP = 1, WN, WB, WR, WQ, WK,
    BP = -1, BN = -2, BB = -3, BR = -4, BQ = -5, BK = -6
};

struct Move {
    int from = -1;
    int to = -1;
    int promotion = EMPTY;
    bool enPassant = false;
    bool castle = false;
};

struct Board {
    std::array<int, 64> squares{};
    bool whiteToMove = true;
    bool castleWK = false;
    bool castleWQ = false;
    bool castleBK = false;
    bool castleBQ = false;
    int enPassant = -1;
    int halfmove = 0;
    int fullmove = 1;
};

int fileOf(int sq) { return sq % 8; }
int rankOf(int sq) { return sq / 8; }
bool onBoard(int file, int rank) { return file >= 0 && file < 8 && rank >= 0 && rank < 8; }
bool isWhite(int piece) { return piece > 0; }
bool isBlack(int piece) { return piece < 0; }

std::string squareName(int sq) {
    std::string out = "a1";
    out[0] = static_cast<char>('a' + fileOf(sq));
    out[1] = static_cast<char>('1' + rankOf(sq));
    return out;
}

int squareFromName(const std::string &text) {
    if (text.size() != 2 || text[0] < 'a' || text[0] > 'h' || text[1] < '1' || text[1] > '8') {
        return -1;
    }
    return (text[1] - '1') * 8 + (text[0] - 'a');
}

char pieceChar(int piece) {
    switch (piece) {
    case WP: return 'P';
    case WN: return 'N';
    case WB: return 'B';
    case WR: return 'R';
    case WQ: return 'Q';
    case WK: return 'K';
    case BP: return 'p';
    case BN: return 'n';
    case BB: return 'b';
    case BR: return 'r';
    case BQ: return 'q';
    case BK: return 'k';
    default: return '.';
    }
}

int pieceFromChar(char c) {
    switch (c) {
    case 'P': return WP;
    case 'N': return WN;
    case 'B': return WB;
    case 'R': return WR;
    case 'Q': return WQ;
    case 'K': return WK;
    case 'p': return BP;
    case 'n': return BN;
    case 'b': return BB;
    case 'r': return BR;
    case 'q': return BQ;
    case 'k': return BK;
    default: return EMPTY;
    }
}

int promotionPiece(char c, bool white) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (c == 'q') return white ? WQ : BQ;
    if (c == 'r') return white ? WR : BR;
    if (c == 'b') return white ? WB : BB;
    if (c == 'n') return white ? WN : BN;
    return EMPTY;
}

std::string moveToString(const Move &move) {
    std::string out = squareName(move.from) + squareName(move.to);
    if (move.promotion != EMPTY) {
        out.push_back(static_cast<char>(std::tolower(pieceChar(move.promotion))));
    }
    return out;
}

bool loadFen(Board &board, const std::string &fen) {
    board = Board{};
    std::istringstream input(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;

    if (!(input >> placement >> side >> castling >> ep >> board.halfmove >> board.fullmove)) {
        return false;
    }

    int rank = 7;
    int file = 0;
    for (char c : placement) {
        if (c == '/') {
            --rank;
            file = 0;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            file += c - '0';
            continue;
        }
        if (!onBoard(file, rank)) return false;
        int piece = pieceFromChar(c);
        if (piece == EMPTY) return false;
        board.squares[rank * 8 + file] = piece;
        ++file;
    }

    board.whiteToMove = side == "w";
    board.castleWK = castling.find('K') != std::string::npos;
    board.castleWQ = castling.find('Q') != std::string::npos;
    board.castleBK = castling.find('k') != std::string::npos;
    board.castleBQ = castling.find('q') != std::string::npos;
    board.enPassant = ep == "-" ? -1 : squareFromName(ep);
    return true;
}

void printBoard(const Board &board) {
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; ++file) {
            std::cout << pieceChar(board.squares[rank * 8 + file]) << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "\n   a b c d e f g h\n";
    std::cout << (board.whiteToMove ? "White" : "Black") << " to move\n";
}

int kingSquare(const Board &board, bool white) {
    int target = white ? WK : BK;
    for (int sq = 0; sq < 64; ++sq) {
        if (board.squares[sq] == target) return sq;
    }
    return -1;
}

bool squareAttacked(const Board &board, int sq, bool byWhite) {
    int file = fileOf(sq);
    int rank = rankOf(sq);

    int pawnRank = rank + (byWhite ? -1 : 1);
    for (int df : {-1, 1}) {
        int f = file + df;
        if (onBoard(f, pawnRank) && board.squares[pawnRank * 8 + f] == (byWhite ? WP : BP)) return true;
    }

    const int knightOffsets[8][2] = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
    for (auto &offset : knightOffsets) {
        int f = file + offset[0];
        int r = rank + offset[1];
        if (onBoard(f, r) && board.squares[r * 8 + f] == (byWhite ? WN : BN)) return true;
    }

    const int bishopDirs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (auto &dir : bishopDirs) {
        int f = file + dir[0];
        int r = rank + dir[1];
        while (onBoard(f, r)) {
            int piece = board.squares[r * 8 + f];
            if (piece != EMPTY) {
                if (piece == (byWhite ? WB : BB) || piece == (byWhite ? WQ : BQ)) return true;
                break;
            }
            f += dir[0];
            r += dir[1];
        }
    }

    const int rookDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto &dir : rookDirs) {
        int f = file + dir[0];
        int r = rank + dir[1];
        while (onBoard(f, r)) {
            int piece = board.squares[r * 8 + f];
            if (piece != EMPTY) {
                if (piece == (byWhite ? WR : BR) || piece == (byWhite ? WQ : BQ)) return true;
                break;
            }
            f += dir[0];
            r += dir[1];
        }
    }

    for (int df = -1; df <= 1; ++df) {
        for (int dr = -1; dr <= 1; ++dr) {
            if (df == 0 && dr == 0) continue;
            int f = file + df;
            int r = rank + dr;
            if (onBoard(f, r) && board.squares[r * 8 + f] == (byWhite ? WK : BK)) return true;
        }
    }
    return false;
}

bool inCheck(const Board &board, bool white) {
    int king = kingSquare(board, white);
    return king >= 0 && squareAttacked(board, king, !white);
}

void addPromotionMoves(std::vector<Move> &moves, int from, int to, bool white) {
    moves.push_back({from, to, white ? WQ : BQ});
    moves.push_back({from, to, white ? WR : BR});
    moves.push_back({from, to, white ? WB : BB});
    moves.push_back({from, to, white ? WN : BN});
}

std::vector<Move> pseudoMoves(const Board &board) {
    std::vector<Move> moves;
    bool white = board.whiteToMove;

    for (int from = 0; from < 64; ++from) {
        int piece = board.squares[from];
        if (piece == EMPTY || isWhite(piece) != white) continue;

        int file = fileOf(from);
        int rank = rankOf(from);

        if (std::abs(piece) == WP) {
            int dir = white ? 1 : -1;
            int startRank = white ? 1 : 6;
            int promoteRank = white ? 6 : 1;
            int oneRank = rank + dir;

            if (onBoard(file, oneRank)) {
                int to = oneRank * 8 + file;
                if (board.squares[to] == EMPTY) {
                    if (rank == promoteRank) addPromotionMoves(moves, from, to, white);
                    else moves.push_back({from, to});

                    int twoRank = rank + 2 * dir;
                    int two = twoRank * 8 + file;
                    if (rank == startRank && board.squares[two] == EMPTY) moves.push_back({from, two});
                }
            }

            for (int df : {-1, 1}) {
                int f = file + df;
                if (!onBoard(f, oneRank)) continue;
                int to = oneRank * 8 + f;
                int target = board.squares[to];
                if (target != EMPTY && isWhite(target) != white) {
                    if (rank == promoteRank) addPromotionMoves(moves, from, to, white);
                    else moves.push_back({from, to});
                }
                if (to == board.enPassant) moves.push_back({from, to, EMPTY, true});
            }
        } else if (std::abs(piece) == WN) {
            const int offsets[8][2] = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
            for (auto &offset : offsets) {
                int f = file + offset[0];
                int r = rank + offset[1];
                if (!onBoard(f, r)) continue;
                int to = r * 8 + f;
                if (board.squares[to] == EMPTY || isWhite(board.squares[to]) != white) moves.push_back({from, to});
            }
        } else if (std::abs(piece) == WB || std::abs(piece) == WR || std::abs(piece) == WQ) {
            const int dirs[8][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            int begin = std::abs(piece) == WB ? 0 : (std::abs(piece) == WR ? 4 : 0);
            int end = std::abs(piece) == WB ? 4 : 8;
            for (int i = begin; i < end; ++i) {
                int f = file + dirs[i][0];
                int r = rank + dirs[i][1];
                while (onBoard(f, r)) {
                    int to = r * 8 + f;
                    int target = board.squares[to];
                    if (target == EMPTY) {
                        moves.push_back({from, to});
                    } else {
                        if (isWhite(target) != white) moves.push_back({from, to});
                        break;
                    }
                    f += dirs[i][0];
                    r += dirs[i][1];
                }
            }
        } else if (std::abs(piece) == WK) {
            for (int df = -1; df <= 1; ++df) {
                for (int dr = -1; dr <= 1; ++dr) {
                    if (df == 0 && dr == 0) continue;
                    int f = file + df;
                    int r = rank + dr;
                    if (!onBoard(f, r)) continue;
                    int to = r * 8 + f;
                    if (board.squares[to] == EMPTY || isWhite(board.squares[to]) != white) moves.push_back({from, to});
                }
            }
            if (white && from == 4 && !inCheck(board, true)) {
                if (board.castleWK && board.squares[5] == EMPTY && board.squares[6] == EMPTY &&
                    !squareAttacked(board, 5, false) && !squareAttacked(board, 6, false)) {
                    moves.push_back({4, 6, EMPTY, false, true});
                }
                if (board.castleWQ && board.squares[1] == EMPTY && board.squares[2] == EMPTY && board.squares[3] == EMPTY &&
                    !squareAttacked(board, 3, false) && !squareAttacked(board, 2, false)) {
                    moves.push_back({4, 2, EMPTY, false, true});
                }
            }
            if (!white && from == 60 && !inCheck(board, false)) {
                if (board.castleBK && board.squares[61] == EMPTY && board.squares[62] == EMPTY &&
                    !squareAttacked(board, 61, true) && !squareAttacked(board, 62, true)) {
                    moves.push_back({60, 62, EMPTY, false, true});
                }
                if (board.castleBQ && board.squares[57] == EMPTY && board.squares[58] == EMPTY && board.squares[59] == EMPTY &&
                    !squareAttacked(board, 59, true) && !squareAttacked(board, 58, true)) {
                    moves.push_back({60, 58, EMPTY, false, true});
                }
            }
        }
    }
    return moves;
}

void applyMove(Board &board, const Move &move) {
    int piece = board.squares[move.from];
    int captured = board.squares[move.to];

    board.squares[move.to] = move.promotion == EMPTY ? piece : move.promotion;
    board.squares[move.from] = EMPTY;

    if (move.enPassant) {
        board.squares[move.to + (board.whiteToMove ? -8 : 8)] = EMPTY;
    }
    if (move.castle) {
        if (move.to == 6) {
            board.squares[5] = WR;
            board.squares[7] = EMPTY;
        } else if (move.to == 2) {
            board.squares[3] = WR;
            board.squares[0] = EMPTY;
        } else if (move.to == 62) {
            board.squares[61] = BR;
            board.squares[63] = EMPTY;
        } else if (move.to == 58) {
            board.squares[59] = BR;
            board.squares[56] = EMPTY;
        }
    }

    if (piece == WK) board.castleWK = board.castleWQ = false;
    if (piece == BK) board.castleBK = board.castleBQ = false;
    if (move.from == 0 || move.to == 0) board.castleWQ = false;
    if (move.from == 7 || move.to == 7) board.castleWK = false;
    if (move.from == 56 || move.to == 56) board.castleBQ = false;
    if (move.from == 63 || move.to == 63) board.castleBK = false;

    board.enPassant = -1;
    if (std::abs(piece) == WP && std::abs(move.to - move.from) == 16) {
        board.enPassant = (move.from + move.to) / 2;
    }

    board.halfmove = (std::abs(piece) == WP || captured != EMPTY || move.enPassant) ? 0 : board.halfmove + 1;
    if (!board.whiteToMove) ++board.fullmove;
    board.whiteToMove = !board.whiteToMove;
}

std::vector<Move> legalMoves(const Board &board) {
    std::vector<Move> legal;
    for (const Move &move : pseudoMoves(board)) {
        Board next = board;
        bool movingWhite = board.whiteToMove;
        applyMove(next, move);
        if (!inCheck(next, movingWhite)) legal.push_back(move);
    }
    return legal;
}

int evaluate(const Board &board) {
    int score = 0;
    for (int piece : board.squares) {
        int value = 0;
        switch (std::abs(piece)) {
        case WP: value = 100; break;
        case WN: value = 320; break;
        case WB: value = 330; break;
        case WR: value = 500; break;
        case WQ: value = 900; break;
        case WK: value = 0; break;
        default: value = 0; break;
        }
        score += piece > 0 ? value : -value;
    }
    return board.whiteToMove ? score : -score;
}

int negamax(Board board, int depth, int alpha, int beta) {
    std::vector<Move> moves = legalMoves(board);
    if (depth == 0 || moves.empty()) {
        if (moves.empty()) {
            if (inCheck(board, board.whiteToMove)) return -INF + board.fullmove;
            return 0;
        }
        return evaluate(board);
    }

    int best = -INF;
    for (const Move &move : moves) {
        Board next = board;
        applyMove(next, move);
        int score = -negamax(next, depth - 1, -beta, -alpha);
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}

Move searchBestMove(const Board &board, int depth) {
    std::vector<Move> moves = legalMoves(board);
    Move best = moves.empty() ? Move{} : moves.front();
    int bestScore = -INF;

    for (const Move &move : moves) {
        Board next = board;
        applyMove(next, move);
        int score = -negamax(next, depth - 1, -INF, INF);
        if (score > bestScore) {
            bestScore = score;
            best = move;
        }
    }
    return best;
}

bool parseMove(const Board &board, const std::string &text, Move &parsed) {
    if (text.size() < 4) return false;
    int from = squareFromName(text.substr(0, 2));
    int to = squareFromName(text.substr(2, 2));
    int promotion = text.size() >= 5 ? promotionPiece(text[4], board.whiteToMove) : EMPTY;

    for (const Move &move : legalMoves(board)) {
        if (move.from == from && move.to == to && move.promotion == promotion) {
            parsed = move;
            return true;
        }
    }
    return false;
}

void setPosition(Board &board, std::istringstream &line) {
    std::string token;
    line >> token;
    if (token == "startpos") {
        loadFen(board, START_FEN);
        line >> token;
    } else if (token == "fen") {
        std::string fen;
        for (int i = 0; i < 6 && line >> token; ++i) {
            if (!fen.empty()) fen += ' ';
            fen += token;
        }
        loadFen(board, fen);
        line >> token;
    }

    if (token == "moves") {
        while (line >> token) {
            Move move;
            if (parseMove(board, token, move)) applyMove(board, move);
        }
    }
}

void uciLoop() {
    Board board;
    loadFen(board, START_FEN);

    std::string text;
    while (std::getline(std::cin, text)) {
        std::istringstream line(text);
        std::string command;
        line >> command;

        if (command == "uci") {
            std::cout << "id name nice-cpp 0.1\n";
            std::cout << "id author Nikhil Gupta\n";
            std::cout << "uciok\n";
        } else if (command == "isready") {
            std::cout << "readyok\n";
        } else if (command == "ucinewgame") {
            loadFen(board, START_FEN);
        } else if (command == "position") {
            setPosition(board, line);
        } else if (command == "d") {
            printBoard(board);
        } else if (command == "go") {
            int depth = 3;
            std::string token;
            while (line >> token) {
                if (token == "depth") line >> depth;
            }
            std::vector<Move> moves = legalMoves(board);
            if (moves.empty()) {
                std::cout << "bestmove 0000\n";
            } else {
                Move best = searchBestMove(board, depth);
                std::cout << "bestmove " << moveToString(best) << '\n';
            }
        } else if (command == "moves") {
            for (const Move &move : legalMoves(board)) std::cout << moveToString(move) << ' ';
            std::cout << '\n';
        } else if (command == "quit") {
            break;
        }
    }
}

} // namespace nice

#ifndef NICE_NO_CONSOLE_MAIN
int main() {
    nice::uciLoop();
    return 0;
}
#endif
