
// X OOX
bool isCapture(bool myColor, bool nextTreeEmptyOrFull[3], bool nextTreePieces[3])
{
    if (nextTreeEmptyOrFull[0] && nextTreeEmptyOrFull[1] && nextTreeEmptyOrFull[2])
        if (nextTreePieces[0] != myColor && nextTreePieces[1] != myColor && nextTreePieces[2] == myColor)
            return true;
    return false;
}

bool isCatureAround(bool myColor, bool EmptyOrFullTab[19][19], bool colorOfPiecesTab[19][19], int x, int y)
{
    int mouvAround[4][2] = {(0, 1), (1, 0), (1, 1), (1, -1)};
    int positivNegative[2] = {1, -1};
    for (int i = 0; i < 4; i++)
    {
        for (int k = 0; i < 2; k++)
        {
            bool EmptyOfFullAround[3];
            bool colorOfPiecesAround[3];
            for (int j = 0; j < 3; j++)
            {
                int xPosition = x + positivNegative[k] * mouvAround[i][0] * (j + 1);
                int yPosition = y + positivNegative[k] * mouvAround[i][1] * (j + 1);
                if (xPosition < 19 && xPosition >= 0 && yPosition < 19 && yPosition >= 0)
                {
                    EmptyOfFullAround[j] = EmptyOrFullTab[xPosition][yPosition];
                    colorOfPiecesAround[j] = colorOfPiecesTab[xPosition][yPosition];
                }
                else
                {
                    break;
                }
                if (isCapture(myColor, EmptyOfFullAround, colorOfPiecesAround))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

// .O O OX | XO O O.
bool isAnThreeMidNotSplitReverse(bool myColor, bool EmptyOrFullLeft[2], bool EmptyOrFullRight[2], bool colorOfPiecesLeft[2], bool colorOfPiecesRight[2])
{
    if (EmptyOrFullLeft[1] && EmptyOrFullRight[0] && colorOfPiecesLeft[1] == myColor && colorOfPiecesRight[0] == myColor)
        if ((EmptyOrFullLeft[0] && !EmptyOrFullRight[1] && colorOfPiecesLeft[0] != myColor) || (!EmptyOrFullLeft[0] && EmptyOrFullRight[1] && colorOfPiecesRight[1] != myColor))
            return true;
    return false;
}

// . O OOX | X O OO.
bool isAnThreeSideNotSplitReverse(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[3], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[3])
{
    if (EmptyOrFullRight[0] && EmptyOrFullRight[1] && colorOfPiecesRight[0] == myColor && colorOfPiecesRight[1] == myColor)
        if ((EmptyOrFullLeft[0] && !EmptyOrFullRight[2] && colorOfPiecesLeft[0] != myColor) ||
            (!EmptyOrFullLeft[0] && EmptyOrFullRight[2] && colorOfPiecesRight[2] != myColor))
            return true;
    return false;
}

// X O .OO. | . O .OOX
bool isAnThreeSideOneSplitReverse(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[4], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[4])
{
    if (!EmptyOrFullRight[0] && EmptyOrFullRight[1] && EmptyOrFullRight[2] && colorOfPiecesRight[1] == myColor && colorOfPiecesRight[2] == myColor)
        if ((EmptyOrFullLeft[0] && !EmptyOrFullRight[3] && colorOfPiecesLeft[0] != myColor) ||
            (!EmptyOrFullLeft[0] && EmptyOrFullRight[3] && colorOfPiecesRight[3] != myColor))
            return true;
    return false;
}

// X O O.O. | . O O.OX
bool isAnThreeSideTwoSplitReverse(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[4], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[4])
{
    if (EmptyOrFullRight[0] && !EmptyOrFullRight[1] && EmptyOrFullRight[2] && colorOfPiecesRight[0] == myColor && colorOfPiecesRight[2] == myColor)
        if ((EmptyOrFullLeft[0] && !EmptyOrFullRight[3] && colorOfPiecesLeft[0] != myColor) ||
            (!EmptyOrFullLeft[0] && EmptyOrFullRight[3] && colorOfPiecesRight[3] != myColor))
            return true;
    return false;
}

// XO. O O. | .O. O OX
bool isAnThreeMidSplitReverse(bool myColor, bool EmptyOrFullLeft[3], bool EmptyOrFullRight[2], bool colorOfPiecesLeft[3], bool colorOfPiecesRight[2])
{
    if (EmptyOrFullLeft[1] && !EmptyOrFullLeft[2] && EmptyOrFullRight[0] && colorOfPiecesRight[0] == myColor && colorOfPiecesLeft[1] == myColor)
        if ((EmptyOrFullLeft[0] && !EmptyOrFullRight[1] && colorOfPiecesLeft[0] != myColor) ||
            (!EmptyOrFullLeft[0] && EmptyOrFullRight[1] && colorOfPiecesRight[1] != myColor))
            return true;
    return false;
}

bool isReverseAround(bool myColor, bool EmptyOrFullTab[19][19], bool colorOfPiecesTab[19][19], int x, int y)
{
    int mouvAround[4][2] = {(0, 1), (1, 0), (1, 1), (1, -1)};
    int positivNegative[2] = {1, -1};
    for (int i = 0; i < 4; i++)
    {
        for (int k = 0; i < 2; k++)
        {
            bool EmptyOfFullLeft[3];
            bool EmptyOfFullRight[3];
            bool colorOfPiecesLeft[3];
            bool colorOfPiecesRight[3];
            for (int j = 0; j < 3; j++)
            {
                int xPosition = x + positivNegative[k] * mouvAround[i][0] * (j + 1);
                int yPosition = y + positivNegative[k] * mouvAround[i][1] * (j + 1);
                if (xPosition < 19 && xPosition >= 0 && yPosition < 19 && yPosition >= 0)
                {
                    // EmptyOfFullAround[j] = EmptyOrFullTab[xPosition][yPosition];
                    // colorOfPiecesAround[j] = colorOfPiecesTab[xPosition][yPosition];
                }
                else
                {
                    break;
                }
                // if (isCapture(myColor, EmptyOfFullAround, colorOfPiecesAround))
                // {
                //     return true;
                // }
            }
        }
    }
    return false;
}

// .O O O.
bool isAnThreeMidNotSplit(bool myColor, bool EmptyOrFullLeft[2], bool EmptyOrFullRight[2], bool colorOfPiecesLeft[2], bool colorOfPiecesRight[2])
{
    if (EmptyOrFullLeft[1] && EmptyOrFullRight[0] && colorOfPiecesLeft[1] == myColor && colorOfPiecesRight[0] == myColor && !EmptyOrFullLeft[0] && !EmptyOrFullRight[1])
        return true;
    return false;
}

// . O OO.
bool isAnThreeSideNotSplit(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[3], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[3])
{
    if (!EmptyOrFullLeft[0] && EmptyOrFullRight[1] && EmptyOrFullRight[0] && !EmptyOrFullRight[2] && colorOfPiecesRight[0] == myColor && colorOfPiecesRight[1] == myColor)
        return true;
    return false;
}

// . O .OO.
bool isAnThreeSideOneSplit(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[4], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[4])
{
    if (!EmptyOrFullRight[0] && EmptyOrFullRight[1] && EmptyOrFullRight[2] && colorOfPiecesRight[1] == myColor && colorOfPiecesRight[2] == myColor && !EmptyOrFullRight[3] && !EmptyOrFullLeft[0])
        return true;
    return false;
}

// . O O.O.
bool isAnThreeSideTwoSplit(bool myColor, bool EmptyOrFullLeft[1], bool EmptyOrFullRight[4], bool colorOfPiecesLeft[1], bool colorOfPiecesRight[4])
{
    if (EmptyOrFullRight[0] && !EmptyOrFullRight[1] && EmptyOrFullRight[2] && colorOfPiecesRight[0] == myColor && colorOfPiecesRight[2] == myColor && !EmptyOrFullRight[3] && !EmptyOrFullLeft[0])
        return true;
    return false;
}

// .O. O O.
bool isAnThreeMidSplit(bool myColor, bool EmptyOrFullLeft[3], bool EmptyOrFullRight[2], bool colorOfPiecesLeft[3], bool colorOfPiecesRight[2])
{
    if (EmptyOrFullLeft[1] && !EmptyOrFullLeft[2] && EmptyOrFullRight[0] && colorOfPiecesRight[0] == myColor && colorOfPiecesLeft[1] == myColor && !EmptyOrFullRight[1] && !EmptyOrFullLeft[0])
        return true;
    return false;
}
