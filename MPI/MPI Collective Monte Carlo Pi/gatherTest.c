#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv)
{
    int rank, size;
    char msg[26];
    char letter;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    letter = (char)(rank + 97);
    MPI_Status status;
    MPI_Gather(&letter, 1, MPI_CHAR,
               msg, 1, MPI_CHAR, 0, MPI_COMM_WORLD);
    if (rank == 0)
    {
        msg[size] = '\0';
        printf("Rank %d received value %s\n", rank, msg);
    }
    MPI_Finalize();
    return 0;
}
