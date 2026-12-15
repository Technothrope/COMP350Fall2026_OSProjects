/* shell.c by TC Connors COMP350 Fall 2026
 * User-space command shell for OS Project C.
 * Communicates with the kernel exclusively via syscall() in userlib.asm.
 */

void syscall(int, int, int, int);

main()
{
	/* bcc requires all local variable declarations at the top of main() */
	char line[80];
	char buffer[13312];
	int sectorsRead;
	int i;

	while (1)
	{
		/* Display the shell prompt (AX = 0 -> printString) */
		syscall(0, "SHELL> ", 0, 0);

		/* Read a line of user input (AX = 1 -> readString) */
		syscall(1, line, 0, 0);

		/* Strip trailing CR (0xd) and LF (0xa) added by readString so filenames
		 * shorter than 6 characters end with 0x0 and match directory entries */
		for (i = 0; i < 80; i++)
		{
			if (line[i] == 0xd || line[i] == 0xa || line[i] == 0x0)
			{
				line[i] = 0x0;
				break;
			}
		}

		/* Step 5: Check for "type <filename>" */
		if (line[0] == 't' && line[1] == 'y' && line[2] == 'p' && line[3] == 'e' && line[4] == ' ')
		{
			/* Read the requested file starting at line + 5 (AX = 3 -> readFile) */
			syscall(3, line + 5, buffer, &sectorsRead);

			if (sectorsRead > 0)
			{
				if (sectorsRead < 26)
				{
					buffer[sectorsRead * 512] = 0x0;
				}
				else
				{
					buffer[13311] = 0x0;
				}
				syscall(0, buffer, 0, 0);
				syscall(0, "\r\n", 0, 0);
			}
			else
			{
				syscall(0, "File not found\r\n", 0, 0);
			}
		}
		/* Step 6: Check for "exec <filename>" */
		else if (line[0] == 'e' && line[1] == 'x' && line[2] == 'e' && line[3] == 'c' && line[4] == ' ')
		{
			/* Load and execute the requested program (AX = 4 -> executeProgram) */
			syscall(4, line + 5, 0, 0);

			/* executeProgram only returns if the program was not found on disk */
			syscall(0, "Program not found\r\n", 0, 0);
		}
		else
		{
			/* Report unrecognized commands */
			syscall(0, "Bad Command!\r\n", 0, 0);
		}
	}
}
