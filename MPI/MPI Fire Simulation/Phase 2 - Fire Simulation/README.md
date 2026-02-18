**Project Phase II: Forest Fire Simulation (MPI)**

**Overview**

For this phase of the project, I’ve built a parallel forest fire simulation that models how a fire might sweep through a place like Yellowstone National Park. The core of the program uses the Halo Exchange framework we developed previously to allow the fire to spread seamlessly across different MPI ranks.

The simulation is a cellular automaton: each process manages its own "chunk" of the forest, and in every generation, trees check their neighbors to see if they should catch fire, age through the burning process, or eventually turn into empty ground.

**Mechanics & Probabilities**

Initial Population: Each cell has a 40% chance of containing a tree. If a tree is placed, I used a random 1–5 scale for age but capped it at 3 to favor "old growth."

Ignition (The Spark): I implemented a lightning strike probability that scales with the size of the forest. 

The Spread: Fire spreads using a Von Neumann neighborhood (North, South, East, West). The base chance for a tree to catch fire from a burning neighbor is 33%.I added a weather system where Rank 0 determines a random wind speed (0–33 mph) and direction, then broadcasts it to the entire world.

Downwind: If the wind is blowing the fire toward a tree, the wind speed is added to the 33% base chance.
Upwind: If the fire has to fight against the wind, the wind speed is subtracted from the chance.

**How to Run It**

First, make sure to build the executable using the provided Makefile:
make

1. Display Mode (Visualizing the Fire)
If you want to watch the fire spread generation-by-generation, run it with a size of 80 or less. I have implemented a "Board Display" that gathers data to Rank 0 and prints a legend-coded grid to the terminal.
mpirun -n 4 ./fire 20

2. Large Scale Mode (Yellowstone Scale)
The program is optimized to handle the large-scale grids discussed in the lab. For a simulation size of 30,000, the board display and sleep timers are automatically disabled to focus on the computation. It will simply report the initial tree density, the generation count, and the final density of the surviving forest once the fire has burned out.
mpirun -n 16 ./fire 30000