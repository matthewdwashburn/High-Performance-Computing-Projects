#!/bin/bash

# Heat simulation and visualization script
# Generates heat data and creates colored images

set -e  # Exit on error

# Configuration
WIDTH=2000
HEIGHT=2000
OUTPUT_DIR="output"
COLOR_MAP="Color/colorHeatMap.data"

# Parse command line args
if [ "$1" != "" ]; then
    WIDTH=$1
fi
if [ "$2" != "" ]; then
    HEIGHT=$2
fi

echo "=== Heat Simulation Pipeline ==="
echo "Grid size: ${WIDTH}x${HEIGHT}"

# Create output directory
mkdir -p "$OUTPUT_DIR"

# Compile heat simulation if needed
if [ ! -f "heat" ] || [ "heat.c" -nt "heat" ]; then
    echo "Compiling heat.c..."
    gcc -O3 -o heat heat.c -lm
fi

# Compile colorIt if needed
if [ ! -f "Color/colorIt" ] || [ "Color/colorIt.c" -nt "Color/colorIt" ]; then
    echo "Compiling colorIt.c..."
    gcc -O3 -o Color/colorIt Color/colorIt.c -lm
fi

# Run heat simulation
echo "Running heat simulation..."
./heat $WIDTH $HEIGHT

# Move data files to output and generate images
echo "Generating images..."
for datafile in iteration_*.data; do
    if [ -f "$datafile" ]; then
        # Extract iteration number (e.g., "0200" from "iteration_0200.data")
        iter=$(echo "$datafile" | sed 's/iteration_\([0-9]*\).data/\1/')

        # Generate image
        outimage="${OUTPUT_DIR}/frame_${iter}.png"
        ./Color/colorIt $WIDTH $HEIGHT "$COLOR_MAP" "$datafile" "$outimage"

        # Move data file to output
        mv "$datafile" "$OUTPUT_DIR/"
    fi
done

echo "=== Generating Video ==="
# Create video from frames using ffmpeg
# -framerate: input fps (how fast to cycle through images)
# -pattern_type glob: use glob pattern for input files
# -i: input pattern
# -c:v libx264: use H.264 codec
# -pix_fmt yuv420p: pixel format for compatibility
# -r: output fps

ffmpeg -y -framerate 15 -pattern_type glob -i "${OUTPUT_DIR}/frame_*.png" \
    -c:v libx264 -pix_fmt yuv420p -r 30 \
    "${OUTPUT_DIR}/heat_simulation.mp4"

echo "=== Done ==="
echo "Output files are in: $OUTPUT_DIR/"
ls -la "$OUTPUT_DIR"/*.png 2>/dev/null | head -5
echo "..."
echo "Total images: $(ls -1 "$OUTPUT_DIR"/*.png 2>/dev/null | wc -l)"
echo ""
echo "Video: ${OUTPUT_DIR}/heat_simulation.mp4"
