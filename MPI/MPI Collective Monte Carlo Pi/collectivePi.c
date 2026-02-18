#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv)
{
    // User input to define number of processes
    int ierr, worldSize, rank;
    long i, j, k;
    ierr = MPI_Init(&argc, &argv);
    ierr = MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    ierr = MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    long insideUnitCircleCount;
    long iterations;
    MPI_Status status;

    // Rank 0 grabs iterations from user
    if (rank == 0)
    {
        iterations = atol(argv[1]);
    }

    // Broadcast iterations to everything
    MPI_Bcast(&iterations, 1, MPI_LONG, 0, MPI_COMM_WORLD);

    // Set calculation variables
    double randX;
    double randY;
    long localInsideUnitCircleCount = 0;

    // Seed random with time and rank
    srand(time(NULL) * (rank + 1) + rank * 123456789);

    // Repeat for number of iterations
    for (j = 0; j < iterations; j++)
    {
        // Generate two random numbers between zero and one for x and y
        randX = (double)rand() / RAND_MAX;
        randY = (double)rand() / RAND_MAX;

        // Check if the point is within the unit circle
        if (randX * randX + randY * randY < 1)
        {
            // If the point is in the unit circle, increment the count
            localInsideUnitCircleCount++;
        }
    }

    // Gather the count from to each rank, sum all of them and gather them at rank 0 inside the insideUnitCircleCount address
    MPI_Reduce(&localInsideUnitCircleCount, &insideUnitCircleCount, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0)
    { // Rank 0 to make final calculation

        // Caclulate the approximation for pi
        double piApproximation;
        // Monte Carlo Method for PI: Points in circle over total points times four
        // Use the insideUnitCircleCount address where all other ranks gathered their sum with reduce
        piApproximation = 4.0 * ((double)insideUnitCircleCount / (iterations * (worldSize)));
        printf("After %ld iterations on %d ranks, the approximate value of pi is: %.10f\n", iterations, worldSize, piApproximation);
    }

    MPI_Finalize();
    return 0;
}
