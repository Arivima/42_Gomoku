#include <iostream>
#include <cstdint>
#include <tuple>
#include <vector>
#include <unordered_map>

const int BOARD_SIZE = 366;
const int PIECE_TYPES = 2;
unsigned long long zobristTablePlayer[2];
unsigned long long zobristTable[PIECE_TYPES][BOARD_SIZE];

void initializeZobristTable()
{
    zobristTablePlayer[0] = ((unsigned long long)rand() << 32) | rand();
    zobristTablePlayer[1] = ((unsigned long long)rand() << 32) | rand();
    srand(time(NULL)); // Seed for randomness
    for (int i = 0; i < PIECE_TYPES; ++i)
    {
        for (int j = 0; j < BOARD_SIZE; ++j)
        {
            zobristTable[i][j] = ((unsigned long long)rand() << 32) | rand();
        }
    }
}

uint64_t nbMinMax = 0;
uint64_t nbHeuristicLocal = 0;
uint64_t nbSort = 0;
uint64_t nbSetPiece = 0;
uint64_t nbUnsetPiece = 0;

std::array<int, 243> heuristicTable = {0};
const int mouvAround[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
const int positivNegative[2] = {1, -1};

enum TTFlag
{
    TT_EXACT,
    TT_LOWERBOUND,
    TT_UPPERBOUND
};

struct TranspositionStruct
{
    uint64_t hash = 0;
    int depth = 0;
    int score = 0;
    TTFlag flag = TT_EXACT;
};

std::unordered_map<uint64_t, TranspositionStruct> transpositionTable;

struct PositionPaterns
{
    int pos[4][5];
    bool valid[4];
};
std::array<PositionPaterns, 361> positionPaternTable;

struct MinMaxResult
{
    int score;
    int x;
    int y;
};

struct ScorePriority
{
    int pos;
    int score;
    int x;
    int y;
};

struct SetPieceResult
{
    bool isSetValid;
    int x;
    int y;
    bool player;
    std::uint8_t captures;
    std::uint8_t around;
    int previousHeuristic;
    int heuristicSet;
    int heuristic[16]{};
};

struct BitBoard
{
    uint64_t bits[6]{};
    bool get(int pos) const
    {
        return (bits[pos >> 6] >> (pos & 63)) & 1ULL;
    }

    void set(int pos)
    {
        bits[pos >> 6] |= 1ULL << (pos & 63);
    }

    void clear(int pos)
    {
        bits[pos >> 6] &= ~(1ULL << (pos & 63));
    }
};

bool isInBoard(int x, int y)
{
    return x >= 0 && x < 19 && y >= 0 && y < 19;
}

int getPosFromXY(int x, int y)
{
    return x + y * 19;
}

void setPositionPaternTab()
{
    for (int i = 0; i < 361; i++)
    {
        const int x = i % 19;
        const int y = i / 19;

        for (int dir = 0; dir < 4; dir++)
        {
            positionPaternTable[i].valid[dir] = true;
            for (int k = -2; k <= 2; k++)
            {
                int tmpX = x + mouvAround[dir][0] * k;
                int tmpY = y + mouvAround[dir][1] * k;

                if (!isInBoard(tmpX, tmpY))
                {
                    positionPaternTable[i].valid[dir] = false;
                    break;
                }
                positionPaternTable[i].pos[dir][k + 2] = getPosFromXY(tmpX, tmpY);
            }
        }
    }
}

void setHeuristicTable()
{
    for (int i = 0; i < 243; i++)
    {
        int totalPlayer0 = 0;
        int totalPlayer1 = 0;
        int tmpI = i;
        for (int j = 0; j < 5; j++)
        {

            int rest = tmpI % 3;
            if (rest)
            {
                if (rest == 1)
                {
                    totalPlayer0 += 1;
                }
                else
                {
                    totalPlayer1 += 1;
                }
            }
            tmpI /= 3;
        }
        if (totalPlayer0 && totalPlayer1)
        {
            continue;
        }
        if (totalPlayer0 == 5)
        {
            heuristicTable[i] = 1000000;
        }
        if (totalPlayer1 == 5)
        {
            heuristicTable[i] = -1000000;
        }
        if (totalPlayer0)
        {
            heuristicTable[i] = 1 << totalPlayer0;
        }
        if (totalPlayer1)
        {
            heuristicTable[i] = -(1 << totalPlayer1);
        }
    }
}

class GomokuBoard
{
private:
public:
    BitBoard cellFull = {0};
    BitBoard colorOfPiecesTab = {0};
    BitBoard pieceAround = {0};
    std::vector<int> listPieceAround;
    std::array<int, 361> listPieceAroundIndex = {-1};
    unsigned long long hash = 0;

    bool computerPlayer = false;
    // int heristic[19][19] = {0};
    int Player0Capture = 0;
    int Player1Capture = 0;
    int totalHeristic = 0;

    uint64_t getTTKeyByPlayer(bool player)
    {
        return hash ^ zobristTablePlayer[player];
    }

    void updatePieceZobristHash(int piece, int pos)
    {
        hash ^= zobristTable[piece][pos];
    }

    void updateCaptureZobristHash(int piece, int nbrCapture)
    {
        hash ^= zobristTable[piece][360 + nbrCapture];
        if (nbrCapture > 1)
            hash ^= zobristTable[piece][360 + nbrCapture - 1];
    }

    int calculHeristiqueLocal(bool player, int x, int y)
    {
        nbHeuristicLocal++;
        int res = 0;
        int pos = getPosFromXY(x, y);
        for (int i = 0; i < 4; i++)
        {

            if (!positionPaternTable[pos].valid[i])
            {
                continue;
            }
            int indexHeuristic = 0;
            for (int k = 0; k < 5; k++)
            {
                indexHeuristic *= 3;
                if (k == 2)
                {
                    if (player)
                    {
                        indexHeuristic += 2;
                    }
                    else
                    {
                        indexHeuristic += 1;
                    }
                }
                else
                {
                    int tmpPos = positionPaternTable[pos].pos[i][k];

                    if (cellFull.get(tmpPos))
                    {
                        if (colorOfPiecesTab.get(tmpPos))
                        {
                            indexHeuristic += 2;
                        }
                        else
                        {
                            indexHeuristic += 1;
                        }
                    }
                }
            }

            if (computerPlayer)
            {
                res -= heuristicTable[indexHeuristic];
            }
            else
            {
                res += heuristicTable[indexHeuristic];
            }
        }
        return res;
    }

    int calculHeristique(int x, int y)
    {
        if ((Player1Capture == 10 && computerPlayer) || (Player0Capture == 10 && !computerPlayer))
        {
            return 1000000;
        }
        if ((Player1Capture == 10 && !computerPlayer) || (Player0Capture == 10 && computerPlayer))
        {
            return -1000000;
        }
        int res = totalHeristic;
        int pos = getPosFromXY(x, y);

        for (int i = 0; i < 4; i++)
        {
            if (!positionPaternTable[pos].valid[i])
            {
                continue;
            }

            int indexHeuristic = 0;
            for (int k = 0; k < 5; k++)
            {
                indexHeuristic *= 3;
                int tmpPos = positionPaternTable[pos].pos[i][k];

                if (cellFull.get(tmpPos))
                {
                    if (colorOfPiecesTab.get(tmpPos))
                    {
                        indexHeuristic += 2;
                    }
                    else
                    {
                        indexHeuristic += 1;
                    }
                }
            }
            if (computerPlayer)
            {
                res -= heuristicTable[indexHeuristic];
            }
            else
            {
                res += heuristicTable[indexHeuristic];
            }
        }

        return res;
    }

    std::uint8_t setLastCaptureAround(bool myColor, int x, int y)
    {
        std::uint8_t res = 0;
        for (int i = 0; i < 4; i++)
        {
            const int xdir = mouvAround[i][0];
            const int ydir = mouvAround[i][1];
            for (int k = 0; k < 2; k++)
            {
                const int x1 = x + positivNegative[k] * xdir;
                const int y1 = y + positivNegative[k] * ydir;
                const int x2 = x + positivNegative[k] * xdir * 2;
                const int y2 = y + positivNegative[k] * ydir * 2;
                const int x3 = x + positivNegative[k] * xdir * 3;
                const int y3 = y + positivNegative[k] * ydir * 3;

                if (isInBoard(x3, y3) &&
                    cellFull.get(getPosFromXY(x1, y1)) &&
                    cellFull.get(getPosFromXY(x2, y2)) &&
                    cellFull.get(getPosFromXY(x3, y3)) &&
                    (colorOfPiecesTab.get(getPosFromXY(x1, y1)) == !myColor) &&
                    (colorOfPiecesTab.get(getPosFromXY(x2, y2)) == !myColor) &&
                    colorOfPiecesTab.get(getPosFromXY(x3, y3)) == myColor)
                {
                    res |= (1 << (i * 2 + k));
                }
            }
        }
        return res;
    }

    bool isCaptureAround(bool myColor, int x, int y)
    {
        for (int i = 0; i < 4; i++)
        {
            const int xdir = mouvAround[i][0];
            const int ydir = mouvAround[i][1];
            for (int k = 0; k < 2; k++)
            {
                const int x1 = x + positivNegative[k] * xdir;
                const int y1 = y + positivNegative[k] * ydir;
                const int x2 = x + positivNegative[k] * xdir * 2;
                const int y2 = y + positivNegative[k] * ydir * 2;
                const int x3 = x + positivNegative[k] * xdir * 3;
                const int y3 = y + positivNegative[k] * ydir * 3;

                if (isInBoard(x3, y3) &&
                    cellFull.get(getPosFromXY(x1, y1)) &&
                    cellFull.get(getPosFromXY(x2, y2)) &&
                    cellFull.get(getPosFromXY(x3, y3)) &&
                    (colorOfPiecesTab.get(getPosFromXY(x1, y1)) == !myColor) &&
                    (colorOfPiecesTab.get(getPosFromXY(x2, y2)) == !myColor) &&
                    colorOfPiecesTab.get(getPosFromXY(x3, y3)) == myColor)
                {
                    return true;
                }
            }
        }
        return false;
    }

    bool checkIsMatchThree(std::string test, char myLine[9])
    {
        for (int i = 0; i < 9; i++)
        {
            if (test[i] != '#' && test[i] != myLine[i])
                return false;
        }
        return true;
    }

    bool isTwoThreeAround(bool myColor, int x, int y)
    {
        int countThree = 0;
        for (int i = 0; i < 4 && countThree < 2; i++)
        {
            char myLine[9] = {'#', '#', '#', '#', 'O', '#', '#', '#', '#'};

            for (int j = 1; j < 5; j++)
            {
                int xRight = x + mouvAround[i][0] * j;
                int yRight = y + mouvAround[i][1] * j;
                int xLeft = x - mouvAround[i][0] * j;
                int yLeft = y - mouvAround[i][1] * j;
                if (isInBoard(xRight, yRight))
                {
                    if (cellFull.get(getPosFromXY(xRight, yRight)))
                    {
                        if (colorOfPiecesTab.get(getPosFromXY(xRight, yRight)) == myColor)
                            myLine[4 + j] = 'O';
                        else
                            myLine[4 + j] = 'X';
                    }
                    else
                        myLine[4 + j] = '.';
                }
                if (isInBoard(xLeft, yLeft))
                {
                    if (cellFull.get(getPosFromXY(xLeft, yLeft)))
                    {
                        if (colorOfPiecesTab.get(getPosFromXY(xLeft, yLeft)) == myColor)
                            myLine[4 - j] = 'O';
                        else
                            myLine[4 - j] = 'X';
                    }
                    else
                        myLine[4 - j] = '.';
                }
            }

            // check .O O O.
            // .O. O O.
            // .O O .O.
            // . O OO.
            // . O .OO.
            // . O O.O.
            // .OO O .
            // .OO. O .
            // .O.O O .
            if (checkIsMatchThree("##.OOO.##", myLine) || checkIsMatchThree("#.O.OO.##", myLine) || checkIsMatchThree("##.OO.O.#", myLine) ||
                checkIsMatchThree("###.OOO.#", myLine) || checkIsMatchThree("###.O.OO.", myLine) || checkIsMatchThree("###.OO.O.", myLine) ||
                checkIsMatchThree("#.OOO.###", myLine) || checkIsMatchThree(".OO.O.###", myLine) || checkIsMatchThree(".O.OO.###", myLine))
            {
                countThree += 1;
                continue;
            }
        }
        return countThree > 1;
    }

    bool isValidPlace(bool myColor, int x, int y)
    {
        if (cellFull.get(getPosFromXY(x, y)))
        {
            return false;
        }
        if (isCaptureAround(myColor, x, y))
        {
            return true;
        }
        return !isTwoThreeAround(myColor, x, y);
    }

    std::uint8_t setAround(int x, int y)
    {
        std::uint8_t res = 0;
        for (int i = 0; i < 4; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                if (isInBoard(x + mouvAround[i][0] * positivNegative[j], y + mouvAround[i][1] * positivNegative[j]) && !cellFull.get(getPosFromXY(x + mouvAround[i][0] * positivNegative[j], y + mouvAround[i][1] * positivNegative[j])))
                {
                    if (!pieceAround.get(getPosFromXY(x + mouvAround[i][0] * positivNegative[j], y + mouvAround[i][1] * positivNegative[j])))
                    {
                        res |= (1 << (i * 2 + j));
                        addPieceAround(getPosFromXY(x + mouvAround[i][0] * positivNegative[j], y + mouvAround[i][1] * positivNegative[j]));
                    }
                }
            }
        }
        return res;
    }

    void setComputerPayer(bool player)
    {
        computerPlayer = player;
    }

    void addPieceAround(int pos)
    {
        if ((pos < 0) && (pos >= 19 * 19))
        {
            return;
        }
        if (pieceAround.get(pos) || cellFull.get(pos))
        {
            return;
        }

        pieceAround.set(pos);
        listPieceAroundIndex[pos] = static_cast<int>(listPieceAround.size());
        listPieceAround.push_back(pos);
    }

    void deletPieceAround(int pos)
    {
        if ((pos < 0) && (pos >= 19 * 19))
        {
            return;
        }
        int index = listPieceAroundIndex[pos];

        if (!pieceAround.get(pos) || index == -1)
        {
            return;
        }
        pieceAround.clear(pos);

        int lastPos = listPieceAround.back();
        listPieceAround[index] = lastPos;
        listPieceAroundIndex[lastPos] = index;

        listPieceAround.pop_back();
        listPieceAround[pos] = -1;
    }

    SetPieceResult setPiece(bool myColor, int x, int y)
    {
        nbSetPiece++;
        SetPieceResult res{};
        res.isSetValid = false;
        res.captures = 0;
        res.around = 0;
        res.previousHeuristic = totalHeristic;
        res.x = x;
        res.y = y;
        res.player = myColor;
        if (!isInBoard(x, y) || !isValidPlace(myColor, x, y))
        {
            return res;
        }
        res.captures = setLastCaptureAround(myColor, x, y);
        res.isSetValid = true;
        updatePieceZobristHash(myColor ? 1 : 0, x + y * 19);
        cellFull.set(getPosFromXY(x, y));
        deletPieceAround(getPosFromXY(x, y));
        myColor
            ? colorOfPiecesTab.set(getPosFromXY(x, y))
            : colorOfPiecesTab.clear(getPosFromXY(x, y));

        res.around = setAround(x, y);
        if (res.captures)
        {
            for (int i = 0; i < 8; i++)
            {
                if (res.captures & 1 << i)
                {
                    if (myColor)
                    {
                        Player1Capture += 2;
                        if (360 + Player1Capture / 2 < 366)
                        {
                            updateCaptureZobristHash(1, Player1Capture / 2);
                        }
                    }
                    else
                    {
                        Player0Capture += 2;
                        if (360 + Player0Capture / 2 < 366)
                        {
                            updateCaptureZobristHash(0, Player0Capture / 2);
                        }
                    }
                    updatePieceZobristHash(!myColor ? 1 : 0, getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2], y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    updatePieceZobristHash(!myColor ? 1 : 0, getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    cellFull.clear(getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2], y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    cellFull.clear(getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    addPieceAround(getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2], y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    addPieceAround(getPosFromXY(x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                }
            }
        }
        res.heuristicSet = calculHeristique(x, y);
        totalHeristic = res.heuristicSet return res;
    }

    // void unsetPiece(bool myColor, int x, int y, std::uint8_t captures, std::uint8_t around)
    void unsetPiece(SetPieceResult prevPiece)
    {
        nbUnsetPiece++;
        int pos = getPosFromXY(prevPiece.x, prevPiece.y);
        cellFull.clear(pos);
        updatePieceZobristHash(prevPiece.player ? 1 : 0, pos);

        colorOfPiecesTab.clear(pos);
        addPieceAround(pos);
        totalHeristic = prevPiece.previousHeuristic;

        if (prevPiece.captures)
        {
            for (int i = 0; i < 8; i++)
            {
                if (prevPiece.captures & (1 << i))
                {
                    if (prevPiece.player)
                    {
                        updateCaptureZobristHash(0, Player1Capture / 2);
                        Player1Capture -= 2;
                    }
                    else
                    {
                        updateCaptureZobristHash(1, Player0Capture / 2);
                        Player0Capture -= 2;
                    }
                    updatePieceZobristHash(!prevPiece.player ? 1 : 0, getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    updatePieceZobristHash(!prevPiece.player ? 1 : 0, getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    cellFull.set(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    cellFull.set(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    if (prevPiece.player)
                    {
                        colorOfPiecesTab.clear(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                        colorOfPiecesTab.clear(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    }
                    else
                    {
                        colorOfPiecesTab.set(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                        colorOfPiecesTab.set(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                    }
                    deletPieceAround(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                    deletPieceAround(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2] * 2, prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2] * 2));
                }
            }
        }
        if (prevPiece.around)
        {
            for (int i = 0; i < 8; i++)
            {
                if ((prevPiece.around & (1 << i)) && isInBoard(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]))
                {
                    deletPieceAround(getPosFromXY(prevPiece.x + mouvAround[i / 2][0] * positivNegative[i % 2], prevPiece.y + mouvAround[i / 2][1] * positivNegative[i % 2]));
                }
            }
        }
    }

    void printAround()
    {
        for (int i = 0; i < 19 * 19; i++)
        {
            if (!(i % 19))
            {
                std::cout << "\n";
            }
            if (pieceAround.get(i))
            {
                std::cout << "X";
            }
            else
            {
                std::cout << ".";
            }
        }
    }

    void print()
    {
        for (int i = 0; i < 19 * 19; i++)
        {
            if (!(i % 19))
            {
                std::cout << "\n";
            }
            if (cellFull.get(i))
            {
                if (colorOfPiecesTab.get(i))
                {
                    std::cout << "0";
                }
                else
                {
                    std::cout << "X";
                }
            }
            else
            {
                std::cout << ".";
            }
        }
    }

    static bool compare(const MinMaxResult &s1, const MinMaxResult &s2)
    {
        return s1.score > s2.score;
    }

    static bool comparePriority(const ScorePriority &s1, const ScorePriority &s2)
    {
        return s1.score > s2.score;
    }

    static bool uncomparePriority(const ScorePriority &s1, const ScorePriority &s2)
    {
        return s1.score < s2.score;
    }

    std::vector<MinMaxResult> MinMaxBase(bool setComputerPlayer, int depth)
    {
        computerPlayer = setComputerPlayer;
        std::vector<ScorePriority> listPriority;
        std::vector<MinMaxResult> bestsMoves;

        std::cout << "\nhere\n"
                  << depth << "\n";

        for (int pos : listPieceAround)
        {
            int x = pos % 19;
            int y = pos / 19;
            int h = calculHeristiqueLocal(computerPlayer, x, y);
            listPriority.push_back({.pos = pos, .score = h, .x = x, .y = y});
        }

        std::sort(listPriority.begin(), listPriority.end(), comparePriority);
        nbSort++;
        for (const ScorePriority &priority : listPriority)
        {
            SetPieceResult resSet = setPiece(computerPlayer, priority.x, priority.y);
            if (!resSet.isSetValid)
            {
                continue;
            }

            int score = subMinMax(depth - 1, !computerPlayer, -100000000, 100000000);

            unsetPiece(resSet);
            bestsMoves.push_back({score, priority.x, priority.y});
        }
        std::sort(bestsMoves.begin(), bestsMoves.end(), compare);
        nbSort++;
        return bestsMoves;
    }

    int subMinMax(int depth, bool player, int alpha, int beta)
    {
        nbMinMax++;
        const uint64_t playerKey = getTTKeyByPlayer(player);

        std::vector<ScorePriority> listPriority;
        listPriority.reserve(listPieceAround.size());

        auto it = transpositionTable.find(playerKey);
        if (it != transpositionTable.end() && it->second.depth >= depth)
        {
            const TranspositionStruct &entry = it->second;

            if (entry.flag == TT_EXACT)
            {
                return entry.score;
            }
            else if (entry.flag == TT_LOWERBOUND)
            {
                alpha = std::max(alpha, entry.score);
            }
            else if (entry.flag == TT_UPPERBOUND)
            {
                beta = std::min(beta, entry.score);
            }

            if (alpha >= beta)
            {
                return entry.score;
            }
        }

        const int searchAlpha = alpha;
        const int searchBeta = beta;

        if (depth <= 0)
        {
            TranspositionStruct node;
            node.hash = playerKey;
            node.depth = depth;
            node.score = totalHeristic;
            node.flag = TT_EXACT;
            transpositionTable[playerKey] = node;
            return totalHeristic;
        }

        for (int pos : listPieceAround)
        {
            int x = pos % 19;
            int y = pos / 19;
            int h = calculHeristiqueLocal(player, x, y);
            listPriority.push_back({.pos = pos, .score = h, .x = x, .y = y});
        }

        if (player == computerPlayer)
        {
            int max = -100000000;
            std::partial_sort(listPriority.begin(), listPriority.begin() + std::min<size_t>(4, listPriority.size()), listPriority.end(), comparePriority);
            nbSort++;
            for (const ScorePriority &priority : listPriority)
            {
                SetPieceResult resSet = setPiece(player, priority.x, priority.y);
                if (!resSet.isSetValid)
                {
                    continue;
                }
                int heristicScore = subMinMax(depth - 1, !player, alpha, beta);
                unsetPiece(resSet);
                max = std::max(max, heristicScore);
                alpha = std::max(alpha, max);
                if (alpha >= beta)
                {
                    break;
                }
            }
            TranspositionStruct node;
            node.hash = playerKey;
            node.depth = depth;
            node.score = max;
            if (max <= searchAlpha)
                node.flag = TT_UPPERBOUND;
            else if (max >= searchBeta)
                node.flag = TT_LOWERBOUND;
            else
                node.flag = TT_EXACT;
            transpositionTable[playerKey] = node;
            return max;
        }
        else
        {
            int min = 100000000;
            std::partial_sort(listPriority.begin(), listPriority.begin() + 4, listPriority.end(), uncomparePriority);
            nbSort++;

            for (const ScorePriority &priority : listPriority)
            {
                SetPieceResult resSet = setPiece(player, priority.x, priority.y);
                if (!resSet.isSetValid)
                {
                    continue;
                }
                int heristicScore = subMinMax(depth - 1, !player, alpha, beta);
                unsetPiece(resSet);
                min = std::min(min, heristicScore);
                beta = std::min(beta, min);
                if (alpha >= beta)
                {
                    break;
                }
            }
            TranspositionStruct node;
            node.hash = playerKey;
            node.depth = depth;
            node.score = min;
            if (min <= searchAlpha)
                node.flag = TT_UPPERBOUND;
            else if (min >= searchBeta)
                node.flag = TT_LOWERBOUND;
            else
                node.flag = TT_EXACT;
            transpositionTable[playerKey] = node;
            return min;
        }
    }
};

int main()
{
    setPositionPaternTab();
    setHeuristicTable();
    initializeZobristTable();
    GomokuBoard game{};
    game.print();

    game.setPiece(false, 10, 10);
    game.setPiece(true, 10, 11);

    std::cout << "\n\n";
    // game.print();
    // std::cout << "\n\n";
    // game.printAround();

    auto res = game.MinMaxBase(false, 5);

    // game.printAround();
    // game.print();
    std::cout << "here --------------------------------------\n";
    // std::cout << "\n\n"
    //           << res[0].x << " " << res[0].y << " " << res[0].score << "\n\n";
    std::cout << "\n\n"
              << res.size() << "\n\n";

    std::cout << "nbMinMax : " << nbMinMax << "\n";
    std::cout << "nbHeuristicLocal : " << nbHeuristicLocal << "\n";
    std::cout << "nbSort : " << nbSort << "\n";
    std::cout << "nbSetPiece : " << nbSetPiece << "\n";
    std::cout << "nbUnsetPiece : " << nbUnsetPiece << "\n";
}