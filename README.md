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
-n  <depth>     Number of processes. (default=1)
-S  <subprcess> Number of threads. (default=1)
-X  <coord>     X coordinate of target point to scale towards. (default=0)
-Y  <coord>     Y coordinate of target point to scale towards. (default=0)
-N  <outputs>   Number of generated images. (default=50)
Some examples are:
./mandel -x -0.5 -y -0.5 -s 0.2
./mandel -x -.38 -y -.665 -s .05 -m 100
./mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n

Standard benchmarks -- 16 *processors*, 50 images, 1000 
Forks are done prior to image calculation, meaning each fork is responsible for some number of images, 
while threads are done during image calculation, making each process responsible to some portion of an image.

    	    1 thread	2 threads	5 threads	10 threads	20 threads	50 threads
1 fork	    3m, 34s	    2m, 20s	    1m, 18s	    50s	        42s	        31s
2 forks	    3m, 6s	    1m, 48s	    1m      	40s	        43s	        31s
5 forks	    1m, 41s	    58s	        42s	        35s	        39s	        35s
10 forks	58s	        36s	        37s	        39s	        39s	        33s
20 forks	41s	        32s         39s	        36s	        38s	        34s
50 forks	31s	        35s	        38s	        35s	        38s	        37s

For the most part, multithreading is more efficient than forks, but both present diminishing returns when used in conjunction
Attempt using just forks or just threads, mixing the two can give a higher performance cost at no benifit.

![Alt text](TimeVersusProcess.png "A graphic of the above data")

Dedicating more processes can give you better times, but expect a logarithmic limit.