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
#include <pthread.h>
#include "jpegrw.h"

// local routines
static int iteration_to_color(int i, int max);
static int iterations_at_point(double x, double y, int max);
static void compute_image(imgRawImage *img, double xmin, double xmax,
									double ymin, double ymax, int max, int proc);
static void show_help();

struct scriptRunner {
	int fromX, toX;
	double xmin, xmax, ymin, ymax;
	imgRawImage *img;
	int max;
};

static void* compute_slice(void* temp);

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
	int    		proc = 			0;
	int    		subProc = 		1;
	int    		nImages = 		50;

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:n:X:Y:N:S:h"))!=-1) {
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
				subProc = atoi(optarg);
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
	if(proc > 0)
	{
		printf("mandel: center:(%lf, %lf) scale:(%lf, %1f) max=%d outdir=%s\niterations=%d target:(%lf, %lf) processes=%d\n"
			,xcenter,ycenter,xscale,yscale,max,outdir,proc,xtarget,ytarget,subProc);
	}
	else
	{
		printf("mandel: center:(%lf, %lf) scale:(%lf, %1f) max=%d outfile=%s\n"
			,xcenter,ycenter,xscale,yscale,max,outfile);
	}

	sem_t *semmy = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	sem_init(semmy, 1, 0);
	int layer = 0;
	if(proc > 0)
	{
		printf("Running...\n");
		for (int i = 1; i < proc; i <<= 1) // This used to be nightmarish, now it's a *lot better.*
		{
			pid_t pid = fork(); // Fork as needed
			if (pid == 0)
				layer += i;
		}
		// Compute the Mandelbrot image
		if(layer >= proc) // Avoid using unused processes
		{
			exit(0);
		}
		char temp[100];
		int minima = (double)layer/proc*nImages;
		int maxima = (double)(layer+1)/proc*nImages;
		printf("Process %d has started...\t(%d, %d)\n", layer, minima, maxima);
		for(int i = minima; i < maxima; i++)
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
			compute_image(img,distX-correction,distX+correction,distY-correction,distY+correction,max,subProc);
			sprintf(temp, "%s%d%s", outdir, i, ".jpg");
			storeJpegImageFile(img, temp);
			freeRawImage(img);
		}
		if(layer != 0) // Not the topmost process
		{
			printf("#");
			sem_post(semmy);
			exit(0);
		}
		else // Topmost process
		{
			printf("#");
			for(int i = 0; i < proc-1; i++)
			{
				sem_wait(semmy);
			}
			printf("\nAll processes have completed.\n");
		}
	}
	else
	{
		// Create a raw image of the appropriate size.
		imgRawImage* img = initRawImage(image_width,image_height);

		// Fill it black
		setImageCOLOR(img,0);

		compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max,subProc);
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
void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int proc )
{
	pthread_t processStack[proc]; // Keeps track of ongoing threads
	struct scriptRunner pointerStack[proc]; // Keeps track of ongoing variables

	for(int i = 0; i < proc; i++)
	{
		struct scriptRunner temp = {(int)((double)i/proc*img->width), (int)((double)(i+1)/proc*img->width), xmin, xmax, ymin, ymax, img, max};
		pointerStack[i] = temp;
		pthread_create(&processStack[i], NULL, compute_slice, &pointerStack[i]);
	}
	for(int i = 0; i < proc; i++)
	{
		pthread_join(processStack[i], NULL);
	}
}

/*
Split the mandlebrot image into vertical slices, then compute each one individually
*/
void* compute_slice(void* scripter)
{
	struct scriptRunner use = *(struct scriptRunner*)scripter;
	for(int j = 0; j < use.img->height; j++)
		for(int i = use.fromX; i < use.toX; i++)
		{
			double x = use.xmin + (double)i*(use.xmax-use.xmin)/use.img->width;
			double y = use.ymin + (double)j*(use.ymax-use.ymin)/use.img->height;
			int iters = iterations_at_point(x,y,use.max);
			setPixelCOLOR(use.img,i,j,iteration_to_color(iters,use.max));
		}
	return NULL;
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
	else 					// Make something *colourful*, start blue, then begin bleeding into other colours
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
	printf("-n <depth>  Number of iterations. (default=1)\n");
	printf("-X <coord>  X coordinate of target point to scale towards. (default=0)\n");
	printf("-Y <coord>  Y coordinate of target point to scale towards. (default=0)\n");
	printf("-S <processes>  Number of subprocesses calculating  (default=0)\n");
	printf("-N <outputs>  Number of generated images. (default=50)\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
