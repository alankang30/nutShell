/*
 * CS252: Systems Programming
 * Purdue University
 * Example that shows how to read one line with simple editing
 * using raw terminal.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define MAX_BUFFER_LINE 2048

extern void tty_raw_mode(void);

// Buffer where line is stored
int line_length;
int line_pos;
char line_buffer[MAX_BUFFER_LINE];

// Simple history array
// This history does not change. 
// Yours have to be updated.
int history_index = 0;
/*
char * history [] = {
	"ls -al | grep x", 
	"ps -e",
	"cat read-line-example.c",
	"vi hello.c",
	"make",
	"ls -al | grep xxx | grep yyy"
};
*/
char * history[1024];
int history_length = 0;//sizeof(history)/sizeof(char *);



void read_line_print_usage()
{
	char * usage = "\n"
		" ctrl-?       Print usage\n"
		" Backspace    Deletes last character\n"
		" up arrow     See last command in the history\n";

	write(1, usage, strlen(usage));
}

/* 
 * Input a line with some basic editing.
 */
char * read_line() {

	// Set terminal in raw mode
	tty_raw_mode();

	line_length = 0;
	line_pos = 0;

	// Read one line until enter is typed
	while (1) {

		// Read one character in raw mode.
		char ch;
		read(0, &ch, 1);
		

		if (ch==10) {
			// <Enter> was typed. Return line

			// Print newline
			write(1,&ch,1);

			break;
		}
		else if (ch == 31) {
			// ctrl-?
			read_line_print_usage();
			line_buffer[0]=0;
			break;
		}
		else if (ch == 8 || ch == 127) {
			// <backspace> was typed. Remove previous character read.

			if (line_pos > 0) {
				// Go back one character
				ch = 8;
				write(1,&ch,1);

				// Write a space to erase the last character read
				ch = ' ';
				write(1,&ch,1);

				// Go back one character
				ch = 8;
				write(1,&ch,1);


				// shift stuff down from line_pos
				for (int i = line_pos; i < line_length; i++) {
					line_buffer[i-1] = line_buffer[i];
				}
				// remove the last char from the end
				line_buffer[line_length-1] = 0;

				line_length--;
				line_pos--;
				// rewrite after the backspaced char
				for (int i = line_pos; i <= line_length; i++) {
					write(1,&line_buffer[i],1);
				}
				// remove the last char from the screen
				ch = ' ';
				write(1,&ch,1);

				ch = 8;
				// move the cursor back
				for (int i = line_length; i >= line_pos; i--) {
					write(1,&ch,1);
				}

				// delete the last letter
				//ch = ' ';
				//write(1,&ch,1);

				//01234
				//ello 
				//^ 

			}
		}
		else if (ch == 1) {
			// home
			ch = 8;
			for (; line_pos > 0; line_pos--) {
				write(1, &ch, 1);
			}
		}
		else if (ch == 5) {
			//	end
			for (; line_pos < line_length; line_pos++) {
				write(1, &line_buffer[line_pos], 1);
			}
		}
		else if (ch == 4) {
			//	delete
			if (line_pos < line_length) {

				//
				//0 2345
				// ^

				// Write a space to erase the current character read
				//ch = ' ';
				//write(1,&ch,1);

				// Go back one character
				//ch = 8;
				//write(1,&ch,1);


				// shift stuff down from line_pos
				for (int i = line_pos+1; i < line_length; i++) {
					line_buffer[i-1] = line_buffer[i];
				}
				// remove the last char from the end
				line_buffer[line_length-1] = 0;

				line_length--;
				//line_pos--;
				// rewrite after the backspaced char
				for (int i = line_pos; i <= line_length; i++) {
					write(1,&line_buffer[i],1);
				}
				// remove the last char from the screen
				ch = ' ';
				write(1,&ch,1);

				ch = 8;
				// move the cursor back
				for (int i = line_length; i >= line_pos; i--) {
					write(1,&ch,1);
				}
			}

		}
		else if (ch==27) {
			// Escape sequence. Read two chars more
			//
			// HINT: Use the program "keyboard-example" to
			// see the ascii code for the different chars typed.
			//
			char ch1; 
			char ch2;
			read(0, &ch1, 1);
			read(0, &ch2, 1);
			if (ch1==91 && ch2==65) {
				// up arrow. Print next line in history.
				// 
				// 0 ls
				// 1 ls -al
				// 2

				history_index=(history_index-1);
				if (history_index < 0) history_index = history_length - 1;

				if (history[history_index]) {

					// Erase old line
					// Print backspaces
					int i = 0;
					for (i =0; i < line_length; i++) {
						ch = 8;
						write(1,&ch,1);
					}

					// Print spaces on top
					for (i =0; i < line_length; i++) {
						ch = ' ';
						write(1,&ch,1);
					}

					// Print backspaces
					for (i =0; i < line_length; i++) {
						ch = 8;
						write(1,&ch,1);
					}	

					// Copy line from history
					strcpy(line_buffer, history[history_index]);
					line_length = strlen(line_buffer);

					/*
					history_index=(history_index-1);
					if (history_index < 0) history_index = history_length - 1;
					*/

					// echo line
					write(1, line_buffer, line_length);

					line_pos = line_length;
				}
			}
			else if (ch1==91 && ch2==66) {
			// down arrow
				// 0 ls
				// 1 ls -al
				// 2
				history_index=(history_index+1);
				if (history_index >= history_length)  history_index = 0;
				if (history[history_index]) {
					// Erase old line
					// Print backspaces
					int i = 0;
					for (i =0; i < line_length; i++) {
						ch = 8;
						write(1,&ch,1);
					}

					// Print spaces on top
					for (i =0; i < line_length; i++) {
						ch = ' ';
						write(1,&ch,1);
					}

					// Print backspaces
					for (i =0; i < line_length; i++) {
						ch = 8;
						write(1,&ch,1);
					}	

					// Copy line from history
					strcpy(line_buffer, history[history_index]);
					line_length = strlen(line_buffer);
					//history_index++;

					// 0 ls
					// 1 ls -al
					// ^


					// echo line
					write(1, line_buffer, line_length);

					line_pos = line_length;
				}
			}
			else if (ch1==91 && ch2==68) {
				// left arrow
				if (line_pos > 0) {
				//decrement line location
				line_pos--;

				//print a backspace 
					ch = 8;
					write(1,&ch,1);
				}
				
			}
			else if (ch1==91 && ch2==67) {
			// right arrow
				
				if (line_pos < line_length) {
					//increment line location
					write(1,&line_buffer[line_pos],1);
					line_pos++;
				}
			}
			else if (ch1==91 && ch2==51) {
				// delete, is also 4
				// shift stuff down from line_pos
				for (int i = line_pos+1; i < line_length; i++) {
					line_buffer[i-1] = line_buffer[i];
				}
				// remove the last char from the end
				line_buffer[line_length-1] = 0;

				line_length--;
				//line_pos--;
				// rewrite after the backspaced char
				for (int i = line_pos; i <= line_length; i++) {
					write(1,&line_buffer[i],1);
				}
				// remove the last char from the screen
				ch = ' ';
				write(1,&ch,1);

				ch = 8;
				// move the cursor back
				for (int i = line_length; i >= line_pos; i--) {
					write(1,&ch,1);
				}
			}
			else if (ch1==91 && ch2==72) {
				// home, is also 1
				ch = 8;
				for (; line_pos > 0; line_pos--) {
					write(1, &ch, 1);
				}

			}
			else if (ch1==91 && ch2==70) {
				// end, is also 5
				for (; line_pos < line_length; line_pos++) {
					write(1, &line_buffer[line_pos], 1);
				}
			}
		}
		else if (ch>=32) {
			// It is a printable character. 

			// Do echo
			//write(1,&ch,1);

			// If max number of character reached return.
			if (line_length==MAX_BUFFER_LINE-2) break; 


			for (int i = line_length; i > line_pos; i--) {
				line_buffer[i] = line_buffer[i-1];
			}

			line_buffer[line_pos] = ch;

			line_length++;

			for (int i = line_pos; i < line_length; i++) {
				write(1,&line_buffer[i],1);
			}

			ch = 8;

			// increment position
			line_pos++;
			for (int i = line_pos; i < line_length; i++) {
				write(1,&ch,1);
			}
		}

	}

	// Add eol and null char at the end of string
	line_buffer[line_length]=10;
	line_length++;
	line_buffer[line_length]=0;

	// add a copy of this to the history
	char* cmd = (char*)malloc(strlen(line_buffer) + 1);
	strcpy(cmd, line_buffer);
	char * enter = strchr(cmd, '\n');
	*enter = 0; // null term at the enter

	history[history_length] = cmd;
	history_length++;
	history_index = history_length; // put the index out of bounds because we aren't at a history entry

	return line_buffer;
}

