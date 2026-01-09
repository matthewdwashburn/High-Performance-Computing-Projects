Image Generation Commands:

make
./colorIt 500 500 colorMap1.data mystery1.data
./colorIt 602 762 colorMap2.data mystery2.data
./colorIt 1156 1472 colorMap3.data mystery3.data
./colorIt 500 500 colorMap4.data mystery4.data
./colorIt 501 500 colorMap5.data mystery5.data

Images:

mystery1 Image - Linear Gradation of Mandelbrot Set

mystery2 Image - X Ray Image of Human Bones, Specifically Upper Ribs, Spine, and Hips

mystery3 Image - Smoke Physics Simulation

mystery4 Image - Zoomed in Section of Mandelbrot Set

mystery5 Image - Logarithmic Gradation of Mandelbrot Set

Color Map Claude AI Prompt: Analyze the data value ranges in mystery1.data through mystery5.data and adjust colorMap1.data through colorMap5.data to create grayscale colormaps for each dataset that that correspond to the difference in integer values in each data set so the contrast in each image displays correctly. Map lower data values to darker colors and higher values to lighter colors (or vice versa as appropriate), ensuring each image displays correctly.

Color Map Claude AI Prompt 2: Analyze the data value ranges and min and max values from mystery1.data and mystery5.data again. Change colorMap1.data so it is a linear gradation for the values in mystery1.data. Change colorMap2.data so it is a non-linear gradulation, from 1 to 1000 with distinct colors for values between 1 and 10 and then less detail between 10 and 100, and even less detail between 100 and 1000. Like a logarithmic gradation.
