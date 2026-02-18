/* hello.c */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

int main(int argc, char **argv)
{
    // Set threads and iterations
    int threadCount = atoi(argv[1]);
    int iterations = atoi(argv[2]);
    int totalInsideCount = 0;

#pragma omp parallel num_threads(8)
    {
        // Set thread variables
        int threadNum = omp_get_thread_num();
        int localThreadCount = omp_get_num_threads();

        // Seed the random
        srand(time(NULL) * (threadNum + 1) + threadNum * 123456789);

        int i;
#pragma omp parallel for private(i) reduction(+ : totalInsideCount)
        for (i = 0; i < iterations; i++)
        {
            // Generate two random numbers between zero and one for x and y
            double randX = (double)rand() / RAND_MAX;
            double randY = (double)rand() / RAND_MAX;

            // Check if the point is within the unit circle
            if (randX * randX + randY * randY < 1)
            {
                // If the point is in the unit circle, increment the count
                totalInsideCount++;
            }
        }
    }

    // Caclulate the approximation for pi
    double piApproximation;
    
    // Monte Carlo Method for PI: Points in circle over total points
    piApproximation = 4.0 * ((double)totalInsideCount / iterations );
    printf("After %d iterations, the approximate value of pi is: %.10f\n", iterations, piApproximation);

    return 0;
}