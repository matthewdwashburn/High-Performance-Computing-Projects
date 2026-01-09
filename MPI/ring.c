#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define CLOCKWISE 1
#define COUNTERCLK 2

int main(int argc, char **argv)
{
    // User input to define number of processes
    int ierr, worldSize, rank;
    ierr = MPI_Init(&argc, &argv);
    ierr = MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    ierr = MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    int myArray[2]; // [messageCount, destination]
    int messageCount = 0;
    int destination;
    int direction;
    int source;
    char directionString[20];
    MPI_Status status;

    // Rank 0 sends initial message
    if (rank == 0)
    {
        // Set a random inital direction
        direction = (rand() % 2) ? CLOCKWISE : COUNTERCLK;
        strcpy(directionString, (direction == CLOCKWISE) ? "clockwise" : "counterclockwise");

        // Set random destination that is not its own rank
        destination = rand() % worldSize;
        if (destination == rank)
        {
            destination = (rank + 1) % worldSize;
        }
        // Initalize array
        messageCount = 1;
        myArray[0] = messageCount;
        myArray[1] = destination;

        // Send to first neighbor based on direction
        int next = (direction == CLOCKWISE) ? 1 : worldSize - 1;
        MPI_Send(myArray, 2, MPI_INT, next, direction, MPI_COMM_WORLD);

        printf("%d: Sending a message %s to Rank %d\n", rank, directionString, destination);
    }

    // Loop until we reach 5 messages, then we break
    while (1)
    {
        // Receive message from any source with any tag and grab status
        MPI_Recv(myArray, 2, MPI_INT, MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

        // Extract info from status and my array
        source = status.MPI_SOURCE;
        direction = status.MPI_TAG;
        messageCount = myArray[0];
        destination = myArray[1];

        // Set string direction
        strcpy(directionString, (direction == CLOCKWISE) ? "clockwise" : "counterclockwise");

        // Display that the message was recieved if this node isn't being terminated
        if (messageCount != -1)
        {
            printf("%d: Recvd msg from %d; ", rank, source);
        }
        else
        { // Otherwise display that the rank is being terminated
            printf("%d: Recvd msg from %d; terminating...\n", rank, source);
        }

        // Check if message is for me
        if (destination == rank)
        {
            printf("It is a message for me!!!\n");

            // Check if this is the last message
            if (messageCount > 4)
            {
                printf("%d: Message limit reached, terminating...\n", rank);
                messageCount = -1; // Termination indication for future ranks
                myArray[0] = messageCount;

                // Reverse direction
                direction = (direction == CLOCKWISE) ? COUNTERCLK : CLOCKWISE;
                strcpy(directionString, (direction == CLOCKWISE) ? "clockwise" : "counterclockwise");

                // Determine next rank based on direction
                int next;
                if (direction == CLOCKWISE)
                {
                    next = (rank + 1) % worldSize;
                }
                else
                {
                    next = (rank - 1 + worldSize) % worldSize;
                }
                // Send termination indicator to next rank
                MPI_Send(myArray, 2, MPI_INT, next, direction, MPI_COMM_WORLD);
                // Break the loop and terminate this rank
                break;
            }

            // Choose a new random rank target
            destination = rand() % worldSize;
            if (destination == rank)
            {
                destination = (rank + 1) % worldSize;
            }
            // Reverse direction
            direction = (direction == CLOCKWISE) ? COUNTERCLK : CLOCKWISE;
            strcpy(directionString, (direction == CLOCKWISE) ? "clockwise" : "counterclockwise");

            // Increment messages
            messageCount++;

            // Set array info
            myArray[0] = messageCount;
            myArray[1] = destination;

            // Display new destination for new message
            printf("%d: Sending a message %s to Rank %d\n", rank, directionString, destination);
        }
        else // Message is not for current rank
        {
            // Check for termination signal
            if (messageCount == -1)
            {
                // Determine next rank based on direction
                int next;
                if (direction == CLOCKWISE)
                {
                    next = (rank + 1) % worldSize;
                }
                else
                {
                    next = (rank - 1 + worldSize) % worldSize;
                }
                // Send termination indicator to next rank
                MPI_Send(myArray, 2, MPI_INT, next, direction, MPI_COMM_WORLD);
                // Break the loop and terminate for this rank
                break;
            }

            // Determine next rank based on direction
            int next;
            if (direction == CLOCKWISE)
            {
                next = (rank + 1) % worldSize;
            }
            else
            {
                next = (rank - 1 + worldSize) % worldSize;
            }
            // Display that you are continuing to forward an existing message
            printf("sending %s to Rank %d\n", directionString, next);
        }

        // Determine next rank based on direction
        int next;
        if (direction == CLOCKWISE)
        {
            next = (rank + 1) % worldSize;
        }
        else
        {
            next = (rank - 1 + worldSize) % worldSize;
        }
        // Forward message to the next rank
        MPI_Send(myArray, 2, MPI_INT, next, direction, MPI_COMM_WORLD);
    }
    MPI_Finalize();
    return 0;
}