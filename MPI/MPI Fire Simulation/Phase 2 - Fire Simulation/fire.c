#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>
#include <time.h>
#include <stdbool.h>

/*
 * Forest Fire Sim - Stage 1 - get Halo Exchange working
 */

// goal: grid[switch][colums][rows]; 2 grids for swapping generations
char **grid[2];

// all dimentions are square; #rows = #cols
int simsiz = 20; // how big is the whole sim (each side)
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
int rankTreeCount;
int totalTreeCount;
int windDirection;
int windSpeed;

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
void fillerup(int gridid, int rcstart, int rcend)
{
    for (i = rcstart; i < rcend; i++)
    {
        for (j = rcstart; j < rcend; j++)
        {
            // Set random variables
            int minAge = 1;
            int maxAge = 5;
            int randNumAge;
            int treeChance = 40;
            int treeRoll = rand() % 100;

            // Generate a random integer between 1 and 5 for tree age
            randNumAge = (rand() % (maxAge - minAge + 1)) + minAge;

            // Set no tree
            if (treeRoll > treeChance)
            {
                grid[gridid][i][j] = 0;
            }
            else if (treeRoll < treeChance) // If there is a tree, set it's age
            {
                // Tree is 3 years old
                if (randNumAge > 2)
                {
                    grid[gridid][i][j] = 3;
                }
                else if (randNumAge == 2)
                { // Two years old
                    grid[gridid][i][j] = 2;
                }
                else if (randNumAge == 1)
                { // One year old
                    grid[gridid][i][j] = 1;
                }
            }
        }
    }
} // fillerup

void startFire(int gridid, int rcstart, int rcend)
{
    for (i = rcstart; i < rcend; i++)
    {
        for (j = rcstart; j < rcend; j++)
        {

            // Calculate the raw probability of a lightning strike
            double strikeChance = 1.0 / ((simsiz * simsiz) / 9.0);

            // Generate a random decimal between 0.0 and 1.0
            double roll = (double)rand() / (double)RAND_MAX;

            // Lightning has striked!
            if (roll < strikeChance)
            {
                grid[gridid][i][j] *= -1;
            }
        }
    }
} // startFire

void spreadFire(char **newboard, char **oldboard, int r, int c)
{
    char currentState = oldboard[r][c];

    // Cell is currently burning (negative)
    if (currentState < 0)
    {
        newboard[r][c] = currentState + 1; // Progress the fire
    }
    // Cell is a healthy tree (positive not 0)
    else if (currentState > 0)
    {
        bool neighborOnFire = false;

        // Store witch direction the fire is coming from
        int fire_ii = 0;
        int fire_jj = 0;

        // Check if any neighbor is burning in the old board
        for (int ii = -1; ii <= 1; ii++)
        {
            for (int jj = -1; jj <= 1; jj++)
            {
                //Skip self
                if (ii == 0 && jj == 0) {
                    continue;
                }

                // Skip corners (Von Neumann neighbors)
                if (abs(ii) + abs(jj) != 1)
                {
                    continue;
                }

                if (oldboard[r + ii][c + jj] < 0)
                {
                    neighborOnFire = true;
                    fire_ii = ii;
                    fire_jj = jj;
                    break;
                }
            }
            if (neighborOnFire)
                break;
        }
        // If neighbor is burning, see if you start on fire as well!
        if (neighborOnFire)
        {
            // Set spread probablility
            int spreadChance = 33;

            // Change probability depending on flame direction and wind
            if (windDirection == 1) // North wind
            { 
                if(fire_ii == -1) spreadChance += windSpeed; // North fire
                if(fire_ii == 1) spreadChance -= windSpeed; // South fire
            } else if(windDirection == 2) // East wind
            {
                if (fire_jj == -1) spreadChance -= windSpeed;  // West fire
                if (fire_jj == 1) spreadChance += windSpeed; // East fire
            } else if(windDirection == 3) // South wind
            {
                if (fire_ii == -1) spreadChance -= windSpeed; // North fire
                if (fire_ii == 1) spreadChance += windSpeed; // South fire
            } else if(windDirection == 4) // West wind
            {
                if (fire_jj == -1) spreadChance += windSpeed; // West fire
                if (fire_jj == 1) spreadChance -= windSpeed; // East fire
            }

            // Make sure probability is between 0 and 100
            // Clamping probability between 0 and 100
            if (spreadChance < 0) spreadChance = 0;
            if (spreadChance > 100) spreadChance = 100;

            if ((rand() % 100) < spreadChance)
            {
                newboard[r][c] = -currentState; // Ignite!
            }
            else
            {
                newboard[r][c] = currentState; // Tree does not ignite
            }
        }
        else
        {
            newboard[r][c] = currentState; // No fire nearby
        }
    }
    // Cell has no tree (0)
    else
    {
        newboard[r][c] = 0; // Empty stays empty
    }
} // spreadFire

void displayFullBoard(int gen, int oldGen)
{
    // Only gather and display if rank 0
    int totalSize = simsiz * simsiz;
    char *fullGrid = NULL;

    if (rank == 0)
    {
        fullGrid = malloc(totalSize * sizeof(char));
    }

    // Each rank's local data (without halos)
    char *localData = malloc(gridsiz * gridsiz * sizeof(char));
    int idx = 0;
    for (int i = 1; i < gridsiz + 1; i++)
    {
        for (int j = 1; j < gridsiz + 1; j++)
        {
            localData[idx++] = grid[oldGen][i][j];
        }
    }

    // Gather all local grids to rank 0
    MPI_Gather(localData, gridsiz * gridsiz, MPI_CHAR,
               fullGrid, gridsiz * gridsiz, MPI_CHAR,
               0, MPI_COMM_WORLD);

    // Rank 0 displays the full board
    if (rank == 0)
    {
        printf("Generation %d:\n", gen);
        printf("Legend: . = empty, 1-3 = tree age, X = tree burning\n\n");

        // Display the assembled grid
        // Ranks are arranged in a grid: n x n (e.g., 4x4 for 16 ranks)
        for (int gridRow = 0; gridRow < n; gridRow++)
        {
            // For each row within a rank's grid
            for (int localRow = 0; localRow < gridsiz; localRow++)
            {
                // For each rank in this row of ranks
                for (int gridCol = 0; gridCol < n; gridCol++)
                {
                    int rankNum = gridRow * n + gridCol;
                    int baseIdx = rankNum * gridsiz * gridsiz + localRow * gridsiz;

                    // Print this rank's row
                    for (int localCol = 0; localCol < gridsiz; localCol++)
                    {
                        char cell = fullGrid[baseIdx + localCol];

                        if (cell == 0)
                            printf(". "); // Cell is empty
                        else if (cell > 0)
                            printf("%d ", cell); // Cell has a live tree (1 to 3)
                        else if (cell < 0)
                            printf("X "); // Cell has a burning tree (-3 to -1)
                        else
                            printf("* "); // Cell is uninitialized 
                    }
                }
                printf("\n");
            }
        }
        printf("\n");
    }

    // Free malloced storage
    free(localData);
    if (rank == 0) {
        free(fullGrid);
    }
} // displayFullBoard

int getRankTreeCount()
{
    int x, y;
    // Reset rank count
    rankTreeCount = 0;
    // Sum up the LRHC
    for (x = 1; x < gridsiz + 1; x++)
    {
        for (y = 1; y < gridsiz + 1; y++)
        {
            // Tree exists
            if (grid[0][y][x] > 0)
            {
                rankTreeCount++;
            }
        }
    }

    return rankTreeCount;
}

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

void rightLeftExch(int oldGen)
{
    // Copy the right-most row
    char sendRightBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendRightBuffer[i] = grid[oldGen][i][gridsiz];
    }
    char recvRightBuffer[halogrsiz];

    // Copy the left-most row
    char sendLeftBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendLeftBuffer[i] = grid[oldGen][i][1];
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
            grid[oldGen][i][0] = recvLeftBuffer[i];
        }
    }

    if (!(rank % n == (n - 1))) // Not on right edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[oldGen][i][gridsiz + 1] = recvRightBuffer[i];
        }
    }

} // rightLeftExch

void downUpExch(int oldGen)
{
    // Copy the bottom row
    char sendDownBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendDownBuffer[i] = grid[oldGen][gridsiz][i];
    }
    char recvDownBuffer[halogrsiz];

    // Copy the top row
    char sendUpBuffer[halogrsiz];
    for (i = 0; i < halogrsiz; i++)
    {
        sendUpBuffer[i] = grid[oldGen][1][i];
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
            grid[oldGen][0][i] = recvUpBuffer[i];
        }
    }

    if (!(rank + n >= world)) // Not on bottom edge
    {
        for (i = 0; i < halogrsiz; i++)
        {
            grid[oldGen][gridsiz + 1][i] = recvDownBuffer[i];
        }
    }

} // downUpExch

void haloExchange(int oldGen)
{
    rightLeftExch(oldGen);
    downUpExch(oldGen);
} // haloExchange

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &world);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    // Seed once per rank
    srand(time(NULL) + rank);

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
    fillerup(0, 1, gridsiz + 1);

    // Only set the wind once on rank 0
    if (rank == 0) {
        // Set wind speed
        int minSpeed = 0;
        int maxSpeed = 33;

        // Generate a random integer for wind speed
        windSpeed = (rand() % (maxSpeed - minSpeed + 1)) + minSpeed;

        // Set wind direction
        int minDirection = 1;
        int maxDirection = 4;

        // Generate a random integer for wind direction (1 = N, 2 = E, 3 = S, 4 = W)
        windDirection = (rand() % (maxDirection - minDirection + 1)) + minDirection;
    }

    // Broadcast to all other ranks so the whole forest has the same weather
    MPI_Bcast(&windSpeed, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&windDirection, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Display wind direction and speed
    if (rank == 0)
    {
        char *dirNames[] = {"None", "North", "East", "South", "West"};
        printf("Wind: %s at %d speed\n", dirNames[windDirection], windSpeed);
    }

    rankTreeCount = 0;
    totalTreeCount = 0;
    rankTreeCount = getRankTreeCount();
    totalTreeCount += rankTreeCount;

    // MPI_Reduce to rank 0 of all LRHC values
    MPI_Reduce(&rankTreeCount, &totalTreeCount, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    // Display inital density
    if (rank == 0)
    {
        double density = (double)totalTreeCount / (simsiz * simsiz);
        printf("Initial Tree Density: %f\n", density);
    }

        // Only display boards for smaller simulations
        if (simsiz <= 80)
        {
            // Print board initially
            displayFullBoard(-1, 0); // -1 to indicate initial state
            if (rank == 0)
            {
                system("sleep 1"); // Sleep for 1 second after creating initial board
            }
        }

        startFire(0, 1, gridsiz + 1);

        int row;
        int col;
        int gen = 0;
        // Simulate the fires until nothing is burning anymore
        while (1)
        {
            // Set new and old gen variables
            int oldGen = gen & 1;
            int newGen = 1 - oldGen;

            // Halo Exchange on the old generation
            haloExchange(oldGen);

            // Only display boards for smaller simulations
            if (simsiz <= 80)
            {
                // Display board every generation
                if (gen % 1 == 0) // All ranks participate in gatherin boards
                {
                    displayFullBoard(gen, oldGen);
                    if (rank == 0) // Pause after every board display
                    {
                        system("sleep 0.2");
                    }
                }
            }

            for (row = 1; row < gridsiz + 1; row++)
            {
                for (col = 1; col < gridsiz + 1; col++)
                {
                    spreadFire(grid[newGen], grid[oldGen], row, col);
                } // next col
            } // next row

            // Count the number of changes in the simulation
            int localChange = 0;
            for (row = 1; row < gridsiz + 1; row++)
            {
                for (col = 1; col < gridsiz + 1; col++)
                {
                    // If something changed
                    if (grid[newGen][row][col] != grid[oldGen][row][col])
                    {
                        localChange++;
                    }
                }
            }

            int globalChange;
            MPI_Allreduce(&localChange, &globalChange, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);

            // Only display changes in each generation for smaller simulations
            if (simsiz <= 80)
            {
                if (rank == 0)
                {
                    printf("Gen %d: Global Changes: %d\n", gen, globalChange);
                }
            }

            // Check if this rank needs to break
            if (globalChange == 0)
            {
                break;
            }
        
            // Increment generation
            gen++;
        }

        rankTreeCount = 0;
        totalTreeCount = 0;
        rankTreeCount = getRankTreeCount();
        totalTreeCount += rankTreeCount;

        // MPI_Reduce to rank 0 of all LRHC values
        MPI_Reduce(&rankTreeCount, &totalTreeCount, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

        // Display final density
        if (rank == 0)
        {
            double density = (double)totalTreeCount / (simsiz * simsiz);
            printf("Final Tree Density: %f\n", density);
        }

        MPI_Finalize();
        return 0;

    } // main
