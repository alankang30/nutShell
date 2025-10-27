
#include <stdlib.h>
#include <stdio.h>
#include <termios.h>
#include <string.h>

/* 
 * Sets terminal into raw mode. 
 * This causes having the characters available
 * immediately instead of waiting for a newline. 
 * Also there is no automatic echo.
 */

struct termios original;

void tty_canonical_mode(void) {
	tcsetattr(0, TCSANOW, &original);
}

void tty_raw_mode(void)
{
	struct termios tty_attr;

	//void (*tty_reset)(void);
	//tty_reset = tty_canonical_mode;
	//struct termios tty_copy = tty_attr;
	
	atexit(tty_canonical_mode);

     
	tcgetattr(0,&tty_attr);
	tcgetattr(0,&original);

	/* Set raw mode. */
	tty_attr.c_lflag &= (~(ICANON|ECHO));
	tty_attr.c_cc[VTIME] = 0;
	tty_attr.c_cc[VMIN] = 1;
     
	tcsetattr(0,TCSANOW,&tty_attr);
	original.c_lflag |= ICANON|ECHO; 

}



