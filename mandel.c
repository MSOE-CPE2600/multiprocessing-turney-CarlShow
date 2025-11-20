/**
 *  @file mandel.c
 *  @brief
 *  	Based on example code found here:
 *  	https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
 *      Converted to use jpg instead of BMP and other minor changes
 *
 *  Modified by:
 *  @name Carl Show
 *  @date November 12th, 2025
 *  
**/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include "jpegrw.h"

// local routines
static int iteration_to_color(int i, int max);
static int iterations_at_point(double x, double y, int max);
static void compute_image(imgRawImage *img, double xmin, double xmax,
									double ymin, double ymax, int max);
static void show_help();

int main( int argc, char *argv[] )
{
	char c;

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = 		"mandel.jpg";
	const char *outdir = 		"mandelSeq/";
	double 		xcenter = 		0;
	double 		ycenter = 		0;
	double 		xtarget = 		0;
	double 		ytarget = 		0;
	double 		xscale = 		4;
	double 		yscale =		0; // calc later
	int    		image_width = 	1000;
	int    		image_height = 	1000;
	int    		max = 			1000;
	int    		proc = 			1;
	int    		speed = 		10;
	int    		nImages = 		50;

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:n:X:Y:N:h"))!=-1) {
		switch(c) 
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 'o':
				outfile = optarg;
				break;
			case 'n':
				proc = atoi(optarg);
				break;
			case 'X':
				xtarget = atof(optarg);
				break;
			case 'Y':
				ytarget = atof(optarg);
				break;
			case 'S':
				ytarget = atoi(optarg);
				break;
			case 'N':
				nImages = atoi(optarg);
				break;
			case 'h':
				show_help();
				exit(1);
				break;
		}
	}

	// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
	yscale = xscale / image_width * image_height;

	// Display the configuration of the image.
	if(proc > 1)
	{
		printf("mandel: center:(%lf, %lf) scale:(%lf, %1f) max=%d outdir=%s\niterations=%d target:(%lf, %lf) speed=%d\n"
			,xcenter,ycenter,xscale,yscale,max,outdir,proc,xtarget,ytarget, speed);
	}
	else
	{
		printf("mandel: center:(%lf, %lf) scale:(%lf, %1f) max=%d outfile=%s\n"
			,xcenter,ycenter,xscale,yscale,max,outfile);
	}

	sem_t *semmy = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	int layer = 0;
	int processes = 1; // Our number of processes
	pid_t pid = 0; // The most recent PID stored
	if(proc > 1)
	{
		int pureProcess = 0; // If our processes are a power of 2
		processes = 2;
		for(int tempProc = proc; tempProc != 1; tempProc = tempProc >> 1) 
		{
			pureProcess += tempProc % 2; // If we have a number of processes that's a power of two...
			processes *= 2;
		}
		if(pureProcess == 0)
			processes /= 2; // ...Correct the value by undershooting; thus, 8 processes is 8 processes and not 16.
		sem_init(semmy, 1, 2*processes);
		for(int i = 1; i < processes; i = i << 1)
		{
			pid = fork();
			layer += (pid == 0)*i;
		}
		sem_post(semmy);
		if(layer >= processes) // Make sure we're not processing more than we should; benifit: no need to wait for child processes
		{
			return 0;
		}
	}

	// Compute the Mandelbrot image
	char temp[100];
	if(processes > 1 && layer < proc)
	{
		int minx = (double)layer/proc*nImages;
		int manx = (double)(layer+1)/proc*nImages;
		printf("Process %d has started... (%d, %d)\n", layer, minx, manx);
		for(int i = minx; i < manx; i++)
		{
			// Create a raw image of the appropriate size.
			imgRawImage* img = initRawImage(image_width,image_height);

			// Fill it black
			setImageCOLOR(img,0);

			double percent = (double)i/nImages;
			double roll = percent;
			double toll = 1-percent;
			double tempScale = (double)xscale*(toll);
			double distX = xcenter+(xtarget*roll);
			double distY = ycenter+(ytarget*roll);
			double correction = tempScale/2;
			compute_image(img,distX-correction,distX+correction,distY-correction,distY+correction,max);
			sprintf(temp, "%s%d%s", outdir, i, ".jpg");
			storeJpegImageFile(img, temp);

			freeRawImage(img);
		}
		printf("Process %d has finished!\n", layer);
		sem_wait(semmy);
		wait(NULL);
	}
	else
	{
		// Create a raw image of the appropriate size.
		imgRawImage* img = initRawImage(image_width,image_height);

		// Fill it black
		setImageCOLOR(img,0);

		compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max);
		storeJpegImageFile(img, outfile);

		freeRawImage(img);
	}
	// free the mallocs

	sem_destroy(semmy);
	return 0;
}




/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
}

/*
Compute an entire Mandelbrot image, writing each point to the given jpeg.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max"
*/

void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max )
{
	int i,j;

	int width = img->width;
	int height = img->height;

	// For every pixel in the image...

	for(j=0;j<height;j++) {

		for(i=0;i<width;i++) {

			// Determine the point in x,y space for that pixel.
			double x = xmin + i*(xmax-xmin)/width;
			double y = ymin + j*(ymax-ymin)/height;

			// Compute the iterations at that point.
			int iters = iterations_at_point(x,y,max);

			// Set the pixel in the bitmap.
			setPixelCOLOR(img,i,j,iteration_to_color(iters,max));
		}
	}
}


/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/
int iteration_to_color( int iters, int max )
{
	int color;
	if(iters == max)		// center area should be black
		color = 0;
	else 					// Make something *colourful*
		color = iters*0xF+(iters/3)*0xF00+(iters/9)*0xF0000;
	return color;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-o <file>   Set output file. (default=mandel.jpg)\n");
	printf("-h          Show this help text.\n");
	printf("If you want to make an image sequence:");
	printf("-n <depth>  Number of iterations. (default=1) [Make sure to set -o to a directory]\n");
	printf("-X <coord>  X coordinate of target point to scale towards. (default=0)\n");
	printf("-Y <coord>  Y coordinate of target point to scale towards. (default=0)\n");
	printf("-S <speed>  Speed of zoom-in. (default=0)\n");
	printf("-N <outputs>  Number of generated images. (default=50)\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
