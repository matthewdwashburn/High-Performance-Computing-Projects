/*
 * Conway's game of Life
 *
 */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/times.h>
#include <unistd.h>

char **board[2];
int ROWSIZ, COLSIZ, LIFECOUNT;
int *XYPOINTS = NULL;

// Prototype functions to make compiler happy
void displayBoard(int type, char **bp);
void loadlife(void);

/*
 *  Fill the edges of the board with data to make a
 *  periodic buffer ("wraparound")
 */
void periodicBuffer(char **theboard, int rowSize, int colSize, int rank, int worldSize) // theboard - a 2D array
{
	int i;
	int j;
	int k;
	// Row copy, top and bottom
	for (i = 0; i < colSize; i++)
	{
		theboard[0][i] = theboard[rowSize - 2][i];
		theboard[rowSize - 1][i] = theboard[1][i];
	}

	// Copy the column on the rightmost edge of the board
	char rightEdgeColumnCopy[rowSize];
	char recieveColumnCopy[rowSize];
	for (k = 0; k < rowSize; k++)
	{
		rightEdgeColumnCopy[k] = theboard[k][colSize - 2];
	}

	// Calculate the next and previous rank
	int nextRank = (rank + 1) % worldSize;
	int prevRank = (rank - 1 + worldSize) % worldSize;

	// Send the copied right edge column to the next rank and recieve the copied column from the previous rank in one command to eliminate deadlock
	MPI_Sendrecv(rightEdgeColumnCopy, rowSize, MPI_CHAR, nextRank, 0, recieveColumnCopy, rowSize, MPI_CHAR, prevRank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	// Column copy, left and right
	for (j = 0; j < rowSize; j++)
	{
		theboard[j][0] = recieveColumnCopy[j];
		theboard[j][colSize - 1] = theboard[j][1];
	}

} // periodicBuffer

/*
 *  newLife - compute the "life" for cell at [row][col]
 *  		using data from oldboard and putting the
 *  		result (the next generation) into the newboard
 */
void newLife(char **newboard, char **oldboard, int r, int c)
{
	int liveNeighbors = 0;
	// Found a life
	if (oldboard[r][c] == 1)
	{
		// Search around a life
		int ii;
		int jj;
		for (ii = -1; ii <= 1; ii++)
		{
			for (jj = -1; jj <= 1; jj++)
			{

				// Skip self
				if (ii == 0 && jj == 0)
				{
					continue;
				}

				// If neighbor is found, increase count
				if (oldboard[r + ii][c + jj] == 1)
				{
					liveNeighbors++;
				}
			}
		}
		// If the life has less than two neighbors, kill it
		if (liveNeighbors < 2)
		{
			newboard[r][c] = 0;
		}
		else if (liveNeighbors >= 4) // If the life has more than three neighbors, kill it
		{
			newboard[r][c] = 0;
		}
		else // If the life has two or three neighbors, keep it alive for the next generation
		{
			newboard[r][c] = 1;
		}
	}
	// Found a dead
	if (oldboard[r][c] == 0)
	{
		// Search around the dead
		int ii;
		int jj;
		for (ii = -1; ii <= 1; ii++)
		{
			for (jj = -1; jj <= 1; jj++)
			{
				// Skip self
				if (ii == 0 && jj == 0)
				{
					continue;
				}
				// If neighbor is found, increase count
				if (oldboard[r + ii][c + jj] == 1)
				{
					liveNeighbors++;
				}
			}
		}
		// If the dead has exactly three neighbors, revive it
		if (liveNeighbors == 3)
		{
			newboard[r][c] = 1;
		}
		else
		{
			newboard[r][c] = 0;
		}
	}
} // newLife

/*
 * create both boards: [0] and [1]
 */
void initBoard(int rowsize, int colsize)
{
	int b, i;

	for (b = 0; b <= 1; b++)
	{
		board[b] = malloc((size_t)(rowsize * sizeof(char *)));
		for (i = 0; i < rowsize; i++)
		{
			board[b][i] = calloc((size_t)colsize, sizeof(char));
		}
	}

} // initBoard

/*
 * Display the current state of life - show live cells as a @, else blank
 *
 * pass in type=0 for raw x,y points;
 * non-0 for ascii board: (1=normal; 2=show halo)
 */
void displayBoard(int type, char **bp)
{
	int row, col;
	int colfirst, rowfirst;
	int colsize, rowsize;

	if (type)
	{
		if (type >= 1)
		{ // just the board
			rowfirst = 1;
			rowsize = ROWSIZ - 1;
			colfirst = 1;
			colsize = COLSIZ - 1;
		}
		else
		{ // include the halo (debugging)
			rowfirst = 0;
			rowsize = ROWSIZ;
			colfirst = 0;
			colsize = COLSIZ;
		}
		// add a delimiter between successive boards (at the top)
		for (col = colfirst; col < colsize; col++)
		{
			printf("-");
		}
		printf("\n");

		for (row = rowfirst; row < rowsize; row++)
		{
			for (col = colfirst; col < colsize; col++)
			{
				printf("%c", bp[row][col] ? '@' : '.'); // live=='@'
			}
			printf("|\n"); // add an edge on the RHS
		}
	}
	else
	{ // i.e., type==0
		// never report on the halo
		printf("%d %d\n", ROWSIZ - 2, COLSIZ - 2);
		for (row = 1; row < ROWSIZ - 1; row++)
		{
			for (col = 1; col < COLSIZ - 1; col++)
			{
				if (bp[row][col])
				{
					printf("%d %d\n", row, col);
				}
			}
		}
	}

} // displayBoard

/*
 *  * read inputfile - two integers per line; first line is size of board
 *   */
void loadlife()
{
	int x, y;
	/* first, read in the board size and the count of how many lifes there are */
	scanf("%d %d %d\n", &ROWSIZ, &COLSIZ, &LIFECOUNT);

	// Malloc the size needed for array of points
	XYPOINTS = malloc(LIFECOUNT * 2 * sizeof(int));

	int lifeIndex = 0;
	/* now read in the existing live cells into board [0] */
	while (scanf("%d %d", &x, &y) != EOF)
	{
		XYPOINTS[lifeIndex++] = x;
		XYPOINTS[lifeIndex++] = y;
	}

} // loadlife

// All the evens send to the odds, and then all the odds send to all the evens for the halo logic

int main(int argc, char **argv)
{
	int row, col;
	int i, j, k;
	int gen, genOut, period;
	int myArray[3];

	int ierr, worldSize, rank;

	ierr = MPI_Init(&argc, &argv);
	ierr = MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
	ierr = MPI_Comm_rank(MPI_COMM_WORLD, &rank);

	// Timing variables
	struct tms time_start, time_end;
	long ticks_per_sec = sysconf(_SC_CLK_TCK);
	double total_compute_time = 0.0;

	if (argc > 1)
	{
		genOut = atoi(argv[1]);
		period = atoi(argv[2]);
	}
	else
	{
		printf("usage: life generations output-frequency < infile\n");
		exit(-1);
	}

	// read inputfile and init array
	if (rank == 0)
	{
		loadlife();
		myArray[0] = ROWSIZ + 2;
		myArray[1] = (COLSIZ / worldSize) + 2;
		myArray[2] = LIFECOUNT;
		fprintf(stderr, "load complete\n");
	}

	// All ranks must broadcast collectively
	MPI_Bcast(myArray, 3, MPI_INT, 0, MPI_COMM_WORLD);

	int localRowSize = myArray[0];
	int localColSize = myArray[1];
	int lifeCount = myArray[2];

	// Malloc memory for the x-y pairs for all non-zero ranks
	if (rank != 0)
	{
		XYPOINTS = malloc(lifeCount * 2 * sizeof(int));
	}

	// Initialize board segment for each rank using given row and col size
	initBoard(localRowSize, localColSize);

	// Broadcast the life starting locations to all ranks
	MPI_Bcast(XYPOINTS, lifeCount * 2, MPI_INT, 0, MPI_COMM_WORLD);

	// Fill board, only if the life space is in the current rank's board segment

	// Get the column to start at for the current rank
	int globalColStart = rank * (localColSize - 2);

	// For all living cells defined in the file
	for (i = 1; i < lifeCount * 2; i += 2)
	{
		// Set variables for the x and y coords
		int x = XYPOINTS[i - 1];
		int y = XYPOINTS[i];

		// Set variable for where the y value is locally for this rank
		int localY = y - globalColStart + 1;

		// Store alive cells only if they are in this rank's segment
		if (localY >= 1 && localY < localColSize - 1)
		{
			board[0][x][localY] = 1;
		}
	}

	for (gen = 0; gen < genOut; gen++)
	{

		times(&time_start);

		periodicBuffer(board[(gen & 1)], localRowSize, localColSize, rank, worldSize);

		for (row = 1; row < localRowSize - 1; row++)
		{
			for (col = 1; col < localColSize - 1; col++)
			{
				if (gen & 1)
				{
					newLife(board[0], board[1], row, col);
				}
				else
				{
					newLife(board[1], board[0], row, col);
				}
			} // next col
		} // next row

		// End the time
		times(&time_end);

		// Add to total compute time
		total_compute_time += (double)(time_end.tms_utime - time_start.tms_utime) / ticks_per_sec;

	} // next gen

	// Count how many alive cells this rank has in their section of the board
	int localLifeCount = 0;
	for (k = 1; k < localRowSize - 1; k++)
	{
		for (j = 1; j < localColSize - 1; j++)
		{
			if (board[1 - (gen & 1)][k][j] == 1)
			{
				localLifeCount++;
			}
		}
	}

	// Create a buffer to store local living cells in this rank
	int *localLifeCells = malloc(localLifeCount * 2 * sizeof(int));
	int index = 0;

	for (k = 1; k < localRowSize - 1; k++)
	{
		for (j = 1; j < localColSize - 1; j++)
		{
			if (board[1 - (gen & 1)][k][j] == 1)
			{
				// Convert to global coordinates by removing the halo offset
				int globalX = k - 1;
				int globalY = globalColStart + j - 1;
				localLifeCells[index++] = globalX;
				localLifeCells[index++] = globalY;
			}
		}
	}

	// Gather counts from all ranks inside rank 0
	int *recvCounts = NULL;
	int *offset = NULL;
	if (rank == 0)
	{
		// malloc the size of array storing the life counts from each other rank
		recvCounts = malloc(worldSize * sizeof(int));
		// Malloc the size of the array storing offsets, specifiying where each rank's data should go in the recieve buffer in gather v
		offset = malloc(worldSize * sizeof(int));
	}

	// Count for the size of the local life cells array to be sent where each alive cell needs enough space for an x-y pair
	int sendCount = localLifeCount * 2;

	// Block and gather each local life count at rank 0 in the recieve counts buffer
	MPI_Gather(&sendCount, 1, MPI_INT, recvCounts, 1, MPI_INT, 0, MPI_COMM_WORLD);

	// Calculate displacements on rank 0
	int totalAliveCount = 0;
	if (rank == 0)
	{
		// Starting at rank 0, the offset is 0
		offset[0] = 0;
		for (i = 0; i < worldSize; i++)
		{
			// For all other ranks
			if (i > 0)
			{
				// Rank i's offset is the previous rank's offset plus the amount of live cells in the previous offset
				offset[i] = offset[i - 1] + recvCounts[i - 1];
			}
			// Add the current rank's count to the total live cell count
			totalAliveCount += recvCounts[i];
		}
	}

	// Create a receive buffer on rank 0 for all living cells
	int *allAliveCells = NULL;
	if (rank == 0)
	{
		// Malloc the size needed to conain all living cells
		allAliveCells = malloc(totalAliveCount * sizeof(int));
	}

	// Gather all alive cells to rank 0 in the all alive cells buffer, sending the local alive x-y pairs,
	// the count of how many total x and y coordinates were sent and recieved, and the offset of where to place the data in allAliveCells
	MPI_Gatherv(localLifeCells, sendCount, MPI_INT, allAliveCells, recvCounts, offset, MPI_INT, 0, MPI_COMM_WORLD);

	// Print results from rank 0
	if (rank == 0)
	{
		// Display row and column size used in life calculation
		printf("%d %d\n", ROWSIZ, COLSIZ);
		// Print all living cell coordinates
		for (i = 0; i < totalAliveCount; i += 2)
		{
			printf("%d %d\n", allAliveCells[i], allAliveCells[i + 1]);
		}

		// Free rank 0 buffers
		free(allAliveCells);
		free(recvCounts);
		free(offset);
	}

	// Free all other rank buffers
	free(localLifeCells);

	// Kill this rank after we have printed all the alive locations
	MPI_Finalize();
	return 0;
} // main
