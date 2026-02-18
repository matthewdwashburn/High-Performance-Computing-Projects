/*
 * heat transfer simulation using Jacobi iteration
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define max(a,b) ((a) >= (b) ? (a) : (b))

/*
 * set the boundary to hot edges but cool top and bottom
 */
void
setBoundary(double **A, int n, int m)
{
    int i,j;

    // Set left side to hot
    for(j=0; j < n; j++) {
        A[j][0] = 90;
    }

    // Set right side to hot
    for(j=0; j < n; j++) {
        A[j][m-1] = 90;
    }

    // Set top side to cool air
    for(i=0; i < m; i++) {
        A[0][i] = 20;
    }

    // Set bottom side to cool air
    for(i=0; i < m; i++) {
        A[n-1][i] = 20;
    }

} // setBoundary

/*
 * implement the cooling posts
 * assume grid is big enough that 10x10 isn't a problem
 */
void
coolingPosts(double **A, int n, int m)
{
     int i,j;
     int leftX = (1/3.0)*n;
     int rightX = (2/3.0)*n;
     int topY = (1/3.0)*m;
     int bottomY = (2/3.0)*m;
    // printf("n: %d, m: %d\nlX: %d, rX: %d, tY: %d, bY: %d\n",n,m,leftX,rightX,topY,bottomY);
     for (i=0;i<10;i++)
     {
       for (j=0;j<10;j++)
       {
         A[leftX-5+i][topY-5+j] = 10;
         A[rightX-5+i][topY-5+j] = 10;
         A[leftX-5+i][bottomY-5+j] = 10;
         A[rightX-5+i][bottomY-5+j] = 10;
       }
     }
} // coolingPosts

/*
 * heat transfer simulation using Jacobi iteration
 *
 * memory is allocated for two complete lattices,
 * to keep new values separate from current values
 *
 * example usage:  a.out 500 800
 * will run with a 500x800 lattice size.
 * default is 2000x2000.
 */
int
main(int argc, char **argv)
{
    int i, j;
    int n, m;
    double **A, **Anew;
    double tol = 0.001;		// tolerance
    double err = 2*tol;
    int iter=0;
    int iter_max=7500; // 25000;

    /* size of the area nxm; default 2000x2000 */
    if (argc < 3) {
	n = m = 2000;
    } else {
	n=atoi(argv[1]);
	m=atoi(argv[2]);
    }

    // allocate memory for the nxm lattice; to hold the current values
    A = (double **) calloc(n, sizeof (double *));
    for (j=0; j < n; j++) {
	A[j] = (double *) calloc(m, sizeof(double));
    }

    // allocate memory for the 2nd nxm lattice; to hold the new values
    Anew = (double **) calloc(n, sizeof (double *));
    for (j=0; j < n; j++) {
	Anew[j] = (double *) calloc(m, sizeof(double));
    }

    /*
     * initialize it to something room-temperature (Centigrade)
     */
    for(j=1; j < n-1; j++) {
	for(i=1; i< m-1; i++) {
	    A[j][i] = 20;
	}
    }

    setBoundary(A, n, m);
    coolingPosts(A, n, m);

    /*
     * jacobi iteration - until we're within tolerance
     */
    while ( err > tol && iter < iter_max) {
	err = 0.0;

	for (j=1; j < n-1; j++) {
	    for(i=1; i< m-1; i++) {
        
        double neighborTempSum = 0;
        double averageNeighborTemp;

        // Get average temp of von neumann neighbors
        for (int jj = -1; jj <= 1; jj++)
        {
            for (int ii = -1; ii <= 1; ii++)
            {
                //Skip self
                if (jj == 0 && ii == 0) {
                    continue;
                }

                // Skip corners (Von Neumann neighbors)
                if (abs(jj) + abs(ii) != 1)
                {
                    continue;
                }

                neighborTempSum += A[j + jj][i + ii];
                
            }
        }

        // Give the new board the average temp of it's neighbors
		Anew[j][i] = neighborTempSum / 4.0;
	      
		// Hint: when parallel, not thread-safe!
		err = max(err, fabs(Anew[j][i] - A[j][i]));

	    } // next i
	} // next j

	/*
	 * reinstall posts each time to avoid special case for
	 * the for loops above
	 */
	coolingPosts(A, n, m);
    coolingPosts(Anew, n, m);

	/* copy new map to old */
	for(j=1; j < n-1; j++) {
	    for(i=1; i< m-1; i++) {
		A[j][i] = Anew[j][i];
	    }
	}

	/* re-enforce boundary */
	// setBoundary(A, n, m);

	iter++;
	// DEBUG or for periodic visualization:
    if (iter%100==0) {
        char fileName[50];
        sprintf(fileName, "iteration_%04d.data", iter);

        FILE *fp = fopen(fileName, "w");

         if (fp == NULL) {
        fprintf(stderr, "Error opening file %s\n", fileName);
        continue;
    }

        // Output to data file
        for(j=0; j < n; j++) {
            for(i=0; i < m-1; i++) {
                fprintf(fp, "%8.5f ", A[j][i]);
            }
        fprintf(fp, "%8.5f\n", A[j][i]);
    }
    
    fclose(fp);
    
    printf("%d %f\n", iter, err);
    }

    } // endwhile
    /*
     * Write this to stderr to avoid mixing in with the values;
     * it can serve as a "checksum" to see if a new version still
     * terminates at the same iteration count, implying the same
     * values were computed.
     */
    fprintf(stderr, "after %d iterations.\n", iter);
} // main
