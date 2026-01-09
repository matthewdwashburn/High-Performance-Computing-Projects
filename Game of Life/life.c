/*
 * Conway's game of Life
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/times.h>
#include <unistd.h>

char **board[2];
int ROWSIZ, COLSIZ;

/*
 *  Fill the edges of the board with data to make a
 *  periodic buffer ("wraparound")
 */
void periodicBuffer(char **theboard) // theboard - a 2D array
{
	int i;
	int j;
	// Row copy
	for (i = 0; i < COLSIZ; i++)
	{
		theboard[0][i] = theboard[ROWSIZ - 2][i];
		theboard[ROWSIZ - 1][i] = theboard[1][i];
	}

	// Column copy
	for (j = 0; j < ROWSIZ; j++)
	{
		theboard[j][0] = theboard[j][COLSIZ - 2];
		theboard[j][COLSIZ - 1] = theboard[j][1];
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

int main(int argc, char **argv)
{
	int row, col;
	int gen, genOut, period;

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
	loadlife();
	fprintf(stderr, "load complete\n");

	for (gen = 0; gen < genOut; gen++)
	{

		if (period > 0 && gen % period == 0)
		{
			displayBoard(period, board[gen & 1]);
			system("sleep 0.05"); // REMOVE for timing experiments
		}
		// Start the time
		times(&time_start);
		periodicBuffer(board[(gen & 1)]);

		for (row = 1; row < ROWSIZ - 1; row++)
		{
			for (col = 1; col < COLSIZ - 1; col++)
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

	if (period == 0 || gen % period != 0)
	{
		displayBoard(period, board[1 - (gen & 1)]); // show last board updated
		if (period > 0)
		{
			printf("gen:%d\n", gen);
		}
	}

	// Display total compute time
	fprintf(stderr, "Total compute time: %.6f seconds\n", total_compute_time);

} // main
