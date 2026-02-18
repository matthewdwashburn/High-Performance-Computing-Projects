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
    long rankZeroBoost;
    MPI_Status status;

    // Rank 0 sends initial message
    if (rank == 0)
    {
        // Grab iterations from user
        long userIterations = atol(argv[1]);

        // Do calculation with rank 0 first so we don't waste a rank

        // Set calculation variables
        double randX;
        double randY;
        long localInsideUnitCircleCount = 0;

        // Seed random with time and rank
        srand(time(NULL) * (rank + 1) + rank * 123456789);

        // Repeat for number of iterations
        for (j = 0; j < userIterations; j++)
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

        // Initialize inside unit circle count to rank 0's result
        rankZeroBoost = localInsideUnitCircleCount;

        for (i = 1; i < worldSize; i++)
        {
            // Send iterations and data container to all other ranks
            MPI_Send(&insideUnitCircleCount, 1, MPI_LONG, i, userIterations, MPI_COMM_WORLD);
        }
    }
    else // If you are not rank 0
    {
        // Receive count from 0 with any tag and grab status
        MPI_Recv(&insideUnitCircleCount, 1, MPI_LONG, 0, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

        // Extract iterations from status
        iterations = status.MPI_TAG;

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

        // Send count to rank 0
        MPI_Send(&localInsideUnitCircleCount, 1, MPI_LONG, 0, iterations, MPI_COMM_WORLD);
    }
    if (rank == 0)
    { // Rank 0 to make final calculation

        // Add up the counts from the other ranks, starting with rank 0's work
        long totalInsideCount = rankZeroBoost;
        for (i = 1; i < worldSize; i++)
        {
            // Recieve counts from each rank
            MPI_Recv(&insideUnitCircleCount, 1, MPI_LONG, i, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
            totalInsideCount += insideUnitCircleCount;
        }

        // Extract iterations from status
        iterations = status.MPI_TAG;

        // Caclulate the approximation for pi
        double piApproximation;
        // Monte Carlo Method for PI: Points in circle over total points times four
        piApproximation = 4.0 * ((double)totalInsideCount / (iterations * (worldSize)));
        printf("After %ld iterations on %d ranks, the approximate value of pi is: %.10f\n", iterations, worldSize, piApproximation);
    }
    MPI_Finalize();
    return 0;
}