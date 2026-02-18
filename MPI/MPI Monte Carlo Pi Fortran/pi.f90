PROGRAM pi
    include 'mpif.h'
    ! Global MPI variables 
    INTEGER ierr, worldSize, rank
    INTEGER i, j, k

    ! Global counts and iterations
    INTEGER iterations
    INTEGER insideUnitCircleCount

    ! Set calculation variables
    REAL randX
    REAL randY
    INTEGER localInsideUnitCircleCount

    ! Caclulate the approximation for pi
    REAL piApproximation

    ! Initialize MPI 
    call MPI_Init(ierr)
    call MPI_Comm_size(MPI_COMM_WORLD, worldSize, ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD, rank, ierr)
    
    ! Set iterations in rank 0
    if (rank .EQ. 0) then
        iterations = 100000000
    end if
    ! Broadcast iterations to all other ranks
    call MPI_Bcast(iterations, 1, MPI_INTEGER, 0, MPI_COMM_WORLD, ierr)

    localInsideUnitCircleCount = 0
    ! Seed random 
    call random_seed()

    ! Repeat for iterations
    DO i = 1, iterations
        ! Get random x and y point
        call random_number(randX)
        call random_number(randY)

        ! Check if its in unit circle
        if(randX * randX + randY * randY .LE. 1) then
        ! Increment local count
        localInsideUnitCircleCount = localInsideUnitCircleCount + 1
        end if
    END DO

    ! Gather the count from to each rank, sum all of them and gather them at rank 0 inside the insideUnitCircleCount address
    call MPI_Reduce(localInsideUnitCircleCount, insideUnitCircleCount, 1, MPI_INTEGER, MPI_SUM, 0, MPI_COMM_WORLD, ierr)
    
    ! Rank 0 makes the final calculation
    if (rank .EQ. 0) then
        ! Monte Carlo Method for PI: Points in circle ocver total points times four
        ! Use the insideUnitCircleCount address where all other ranks gathered their sum with reduce
        piApproximation = 4.0 * (REAL(insideUnitCircleCount) / REAL(iterations * (worldSize)))
        WRITE(*, 100) iterations, worldSize, piApproximation
        100 FORMAT("After ", I0, " iterations on ", I0, " ranks, the approximate value of pi is: ", F12.10 )
    end if

    ! End MPI
    call MPI_Finalize(ierr)
END PROGRAM pi