/************************************************
 *  serial communication demo
 *  by tangdd@up-tech.com
 *  2010-06-22
 *
*************************************************/


#include <termios.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/signal.h>
#include <pthread.h>

#include "global.h"


/*--------------------------------------------------------*/

int main(int argc,char** argv)
{

	ComPthreadMonitorStart();
	printf("start com monitor\n");

	ComPthreadMonitorExit();
	printf("exit com monitor");
	
        exit(0);
}

