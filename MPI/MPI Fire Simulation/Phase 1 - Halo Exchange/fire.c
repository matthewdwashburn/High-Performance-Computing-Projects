#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/*
 * Forest Fire Sim - Stage 1 - get Halo Exchange working
 */

// goal: grid[switch][colums][rows]; 2 grids for swapping generations
char **grid[2];

// all dimentions are square; #rows = #cols
int simsiz = 2000; // how big is the whole sim (each side)
int gridsiz;       // how big is our piece (each side)
int halogrsiz;     // how big is our piece with the halo

// Global MPI variables
int rank, world;
int left;
int right;
int n;
int up;
int down;
int i, j, k;

/*
 * create both grids: [0] and [1]
 */
void initGrid(int colsize, int rowsize)
{
    int b, i;

    for (b = 0; b <= 1; b++)
    { // for each grid

        /* allocate the row pointers */
        grid[b] = malloc((size_t)(rowsize * sizeof(char *)));

        /* allocate space for the grid data */
        grid[b][0] = calloc((size_t)rowsize * (size_t)colsize, sizeof(char));

        /* assign all the row pointers */
        for (i = 1; i < rowsize; i++)
        {
            grid[b][i] = grid[b][i - 1] + colsize;
        }
    }

} // initGrid

/*
 * fillerup  - fill the grid with data
 *     gridid - which of the two grids to fill
 *     rcstart - starting position within the grid
 *     rcend - ending position within the grid
 *     value - the value to put in those locations
 *
 *     remember: grid is square, so start, end are same for row and col
 */
void fillerup(int gridid, int rcstart, int rcend, char value)
{
    for (i = rcstart; i < rcend; i++)
    {
        for (j = rcstart; j < rcend; j++)
        {
            grid[gridid][i][j] = value;
        }
    }
    // TODO

} // fillerup

void sendRight(char sendRightBuffer[halogrsiz])
{
    // Don't go out of bounds to the right
    if (!(rank % n == (n - 1)))
    {
        MPI_Send(sendRightBuffer, halogrsiz, MPI_CHAR, right, 0, MPI_COMM_WORLD);
    }
} // sendRight

void recvRight(char recvRightBuffer[halogrsiz])
{
    // Don't go out of bounds to the right
    if (!(rank % n == (n - 1)))
    {
        MPI_Recv(recvRightBuffer, halogrsiz, MPI_CHAR, right, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
} // recvRight

void sendLeft(char sendLeftBuffer[halogrsiz])
{
    // Don't go out of bounds to the left
    if (!(rank % n == 0))
    {
        MPI_Send(sendLeftBuffer, halogrsiz, MPI_CHAR, left, 0, MPI_COMM_WORLD);
    }
} // sendLeft

void recvLeft(char recvLeftBuffer[halogrsiz])
{
    // Don't go out of bounds to the left
    if (!(rank % n == 0))
    {
        MPI_Recv(recvLeftBuffer, halogrsiz, MPI_CHAR, left, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
} // recvLeft

void sendUp(char sendUpBuffer[halogrsiz])
{
    // Don't go out of bounds up
    if (!(rank - n < 0))
    {
        MPI_Send(sendUpBuffer, halogrsiz, MPI_CHAR, up, 0, MPI_COMM_WORLD);
    }
} // sendUp

void recvUp(char recvUpBuffer[halogrsiz])
{
    // Don't go out of bounds up
    if (!(rank - n < 0))
    {
        MPI_Recv(recvUpBuffer, halogrsiz, MPI_CHAR, up, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
} // recvUp

void sendDown(char sendDownBuffer[halogrsiz])
{
    // Don't go out of bounds down
    if (!(rank + n >= world))
    {
        MPI_Send(sendDownBuffer, halogrsiz, MPI_CHAR, down, 0, MPI_COMM_WORLD);
    }
} // sendDown

void recvDown(char recvDownBuffer[halogrsiz])
{
    // Don't go out of bounds down
    if (!(rank + n >= world))
    {
        MPI_Recv(recvDownBuffer, halogrsiz, MPI_CHAR, down, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
} // recvDown

void rightLeftExch()
{
    // Copy the right-most row
    char sendRightBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendRightBuffer[i] = grid[0][i][gridsiz];
    }
    char recvRightBuffer[halogrsiz];

    // Copy the left-most row
    char sendLeftBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendLeftBuffer[i] = grid[0][i][1];
    }
    char recvLeftBuffer[halogrsiz];

    // Use row number for even/odd pattern
    int row = rank / n;
    if ((row & 1) == 0) // Even rows
    {                   // even ranks
        sendRight(sendRightBuffer);
        recvLeft(recvLeftBuffer);
        sendLeft(sendLeftBuffer);
        recvRight(recvRightBuffer);
    }
    else
    { // odd ranks
        sendLeft(sendLeftBuffer);
        recvRight(recvRightBuffer);
        sendRight(sendRightBuffer);
        recvLeft(recvLeftBuffer);
    }

    // Write received data into halos (only if not on edge)
    if (!(rank % n == 0)) // Not on left edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[0][i][0] = recvLeftBuffer[i];
        }
    }

    if (!(rank % n == (n - 1))) // Not on right edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[0][i][gridsiz + 1] = recvRightBuffer[i];
        }
    }

} // rightLeftExch

void downUpExch()
{
    // Copy the bottom row
    char sendDownBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendDownBuffer[i] = grid[0][gridsiz][i];
    }
    char recvDownBuffer[halogrsiz];

    // Copy the top row
    char sendUpBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendUpBuffer[i] = grid[0][1][i];
    }
    char recvUpBuffer[halogrsiz];

    // Use col number for even/odd pattern
    int col = rank % n;
    if ((col & 1) == 0) // Even columns
    {                   // even ranks
        sendDown(sendDownBuffer);
        recvUp(recvUpBuffer);
        sendUp(sendUpBuffer);
        recvDown(recvDownBuffer);
    }
    else
    { // odd ranks
        sendUp(sendUpBuffer);
        recvDown(recvDownBuffer);
        sendDown(sendDownBuffer);
        recvUp(recvUpBuffer);
    }

    // Write received data into halos (only if not on edge)
    if (!(rank - n < 0)) // Not on top edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[0][0][i] = recvUpBuffer[i];
        }
    }

    if (!(rank + n >= world)) // Not on bottom edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[0][gridsiz + 1][i] = recvDownBuffer[i];
        }
    }

} // downUpExch

void haloExchange()
{
    rightLeftExch();
    downUpExch();
} // haloExchange

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &world);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    // Set MPI variables
    left = rank - 1;
    right = rank + 1;
    n = sqrt(world);
    up = rank - n;
    down = rank + n;

    if (argc > 1)
    {
        simsiz = atoi(argv[1]);
    }
    gridsiz = simsiz / sqrt(world);
    halogrsiz = gridsiz + 2;

    initGrid(halogrsiz, halogrsiz);
    fillerup(0, 1, gridsiz + 1, rank);

    // Halo Exchange
    haloExchange();

    int x, y;
    int tmpCount = 0;
    int rankCount = 0;
    int totalCount = 0;
    // Sum up the LRHC
    for (x = -1; x <= 1; x++)
    {
        for (y = -1; y <= 1; y++)
        {
            tmpCount = grid[0][gridsiz + y][gridsiz + x];
            rankCount += tmpCount;
        }
    }

    // MPI_Reduce to rank 0 of all LRHC values
    MPI_Reduce(&rankCount, &totalCount, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0)
    {
        printf("Total LRHC Count: %d\n", totalCount);
    }

    MPI_Finalize();
    return 0;

} // main
