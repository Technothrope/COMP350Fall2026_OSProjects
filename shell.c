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
	/* Project D, Step 2 variables for the dir command */
	char dir[512];
	char filename[7];
	char sizeStr[4];
	int entry;
	int j;
	int sectorCount;
	int tens;
	/* Project D, Step 5 variable for the copy command */
	int arg2;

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
		/* Project D, Step 2: Check for "dir" */
		else if (line[0] == 'd' && line[1] == 'i' && line[2] == 'r' && line[3] == 0x0)
		{
			/* Load the Directory (sector 2) via AX = 2 (readSector) */
			syscall(2, dir, 2, 0);

			/* Step through all 16 directory entries (32 bytes each) */
			for (entry = 0; entry < 512; entry = entry + 32)
			{
				/* List only extant (non-deleted) entries where first byte != 0 */
				if (dir[entry] != 0x0)
				{
					/* Copy the 6-byte filename and guarantee null termination */
					for (j = 0; j < 6; j++)
					{
						filename[j] = dir[entry + j];
					}
					filename[6] = 0x0;

					/* Count non-zero sector entries in bytes 6..31 */
					sectorCount = 0;
					for (j = 6; j < 32; j++)
					{
						if (dir[entry + j] != 0x0)
						{
							sectorCount++;
						}
						else
						{
							break;
						}
					}

					/* Convert sectorCount (0..26) to ASCII without / or % for ld86 */
					tens = 0;
					while (sectorCount >= 10)
					{
						sectorCount = sectorCount - 10;
						tens++;
					}

					if (tens > 0)
					{
						sizeStr[0] = tens + '0';
						sizeStr[1] = sectorCount + '0';
						sizeStr[2] = 0x0;
					}
					else
					{
						sizeStr[0] = sectorCount + '0';
						sizeStr[1] = 0x0;
					}

					/* Print filename and sector count */
					syscall(0, filename, 0, 0);
					syscall(0, " - ", 0, 0);
					syscall(0, sizeStr, 0, 0);

					if (tens == 0 && sectorCount == 1)
					{
						syscall(0, " sector\r\n", 0, 0);
					}
					else
					{
						syscall(0, " sectors\r\n", 0, 0);
					}
				}
			}
		}
		/* Project D, Step 3: Check for "del <filename>" */
		else if (line[0] == 'd' && line[1] == 'e' && line[2] == 'l' && line[3] == ' ')
		{
			/* Delete the requested file starting at line + 4 (AX = 7 -> deleteFile) */
			syscall(7, line + 4, 0, 0);
		}
		/* Project D, Step 5: Check for "copy <filename1> <filename2>" */
		else if (line[0] == 'c' && line[1] == 'o' && line[2] == 'p' && line[3] == 'y' && line[4] == ' ')
		{
			/* Find the space separating filename1 and filename2 */
			arg2 = 0;
			for (i = 5; i < 80; i++)
			{
				if (line[i] == 0x0)
				{
					break;
				}
				if (line[i] == ' ')
				{
					/* Null-terminate filename1 in place */
					line[i] = 0x0;
					arg2 = i + 1;
					break;
				}
			}

			/* Skip any extra spaces before filename2 */
			while (arg2 > 0 && arg2 < 80 && line[arg2] == ' ')
			{
				arg2++;
			}

			/* Require both filename1 and filename2 to be present */
			if (line[5] != 0x0 && arg2 > 0 && arg2 < 80 && line[arg2] != 0x0)
			{
				/* Read filename1 into buffer (AX = 3: BX=filename, CX=buffer, DX=&sectorsRead) */
				syscall(3, line + 5, buffer, &sectorsRead);

				if (sectorsRead > 0)
				{
					/* Write buffer to filename2 (AX = 8: BX=buffer, CX=filename, DX=sectors) */
					syscall(8, buffer, line + arg2, sectorsRead);
				}
				else
				{
					syscall(0, "File not found\r\n", 0, 0);
				}
			}
			else
			{
				syscall(0, "Bad Command!\r\n", 0, 0);
			}
		}
		else
		{
			/* Report unrecognized commands */
			syscall(0, "Bad Command!\r\n", 0, 0);
		}
	}
}
