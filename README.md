# System Programming Lab 11 Multiprocessing
This program is designed to create an simulate a mandlebrot zoom
Use the makefile to begin!
Use: mandel
-m  <max>       The maximum number of iterations per point. (default=1000)
-x  <coord>     X coordinate of image center point. (default=0)
-y  <coord>     Y coordinate of image center point. (default=0)
-s  <scale>     Scale of the image in Mandlebrot coordinates (X-axis). (default=4)
-W  <pixels>    Width of the image in pixels. (default=1000)
-H  <pixels>    Height of the image in pixels. (default=1000)
-o  <file>      Set output file. (default=mandel.jpg)
-h              Show this help text.
If you want to make an image sequence:
-n  <depth>     Number of iterations. (default=1) [Make sure to set -o to a directory]
-X  <coord>     X coordinate of target point to scale towards. (default=0)
-Y  <coord>     Y coordinate of target point to scale towards. (default=0)
-N  <outputs>   Number of generated images. (default=50)
Some examples are:
./mandel -x -0.5 -y -0.5 -s 0.2
./mandel -x -.38 -y -.665 -s .05 -m 100
./mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n

Standard benchmarks -- 16 *processors*, 50 images, 1000 
1 process: 2 minutes.
2 processes: 1 minute, 45 seconds.
5 processes: 1 minute.
10 processes: 36 seconds.
20 processes: 27 seconds.
50 processes: 20 seconds.

![Alt text](TimeVersusProcess.png "A graphic of the above data")

Dedicating more processes can give you better times, but expect a logarithmic limit.