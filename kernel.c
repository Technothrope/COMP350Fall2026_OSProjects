/* kernel.c TC Connors COMP350 Fall 2026 based off of 
Dr. Margaret Black code */

/* Function prototypes (declarations):
 * Because main() must be the first function in kernel.c, these lines tell
 * the bcc compiler each helper function's name, return type, and parameter
 * type before main() calls them. */
void printString(char*); /* Prints a null-terminated character array to the screen */
void printChar(char);    /* Prints a single ASCII character at the cursor */
/* Prototype for Step 2:
 * Tells bcc that readString returns nothing (void) and accepts a pointer to
 * the first element of a character array (minimum 80 bytes) where keyboard
 * input will be stored. */
void readString(char*);
/* Prototype for Step 3:
 * Tells bcc that readSector returns nothing (void) and takes two parameters:
 * a character array (at least 512 bytes) to hold the sector data, and the
 * integer sector number to read from diskc.img. */
void readSector(char*, int);
/* Prototype for Step 4:
 * Tells bcc that handleInterrupt21 returns nothing (void) and accepts four
 * integer parameters corresponding to the CPU registers AX, BX, CX, and DX
 * pushed onto the stack by _interrupt21ServiceRoutine in kernel.asm. */
void handleInterrupt21(int, int, int, int);
/* Prototype for Project C, Step 1:
 * Reads a file from the disk file system into buffer and stores the number
 * of 512-byte sectors read into the integer pointed to by sectorsRead. */
void readFile(char*, char*, int*);
/* Prototypes for Project C, Step 2:
 * Loads an executable file into segment 0x2000 and transfers CPU control to it. */
void executeProgram(char*);
void launchProgram(int);
/* Prototype for Project C, Step 3:
 * Terminates the currently running user program. */
void terminate();
/* Prototype for Project D, Step 1:
 * Writes 512 bytes from buffer to the specified disk sector via BIOS int 0x13. */
void writeSector(char*, int);
/* Prototype for Project D, Step 3:
 * Deletes a file by zeroing the first byte of its Directory entry and
 * freeing all of its allocated sectors in the Disk Map. */
void deleteFile(char*);
/* Prototype for Project D, Step 4:
 * Writes numberOfSectors 512-byte sectors from buffer to diskc.img under filename. */
void writeFile(char*, char*, int);

main()
{
	/* Initialize interrupt 0x21 vector and execute shell via AX = 4 */
	makeInterrupt21();
	/* interrupt(0x21, 8, "this is a test message", "testmg", 3); test from D, step 4 */
	interrupt(0x21, 4, "shell", 0, 0);

	/* executeProgram does not return when shell is found and launched */
	/* Infinite loop keeps the kernel halted so it does not crash the simulator */
	while (1){}
}

/* printString implementation:
 * Takes a pointer to the first character of a string (character array) and
 * steps through it one index at a time. Each character is sent to printChar()
 * until the loop encounters the null terminator (0x0) at the end of the string. */
void printString(char* chars)
{
	int i;
	i = 0;

	/* Repeat until the end-of-string marker (0x0) is reached */
	while (chars[i] != 0x0)
	{
		printChar(chars[i]); /* Print the current character */
		i++;                 /* Move to the next element in the array */
	}
}

/* printChar implementation:
 * Invokes the assembly interrupt() routine to trigger BIOS video interrupt 0x10:
 * - 0x10: BIOS video I/O interrupt number
 * - 0xe * 256 + c: Combines AH = 0xE (print character at cursor) in the high
 *   byte and AL = c (ASCII code of the character) in the low byte to form AX
 * - 0, 0, 0: Unused BX, CX, and DX registers. */
void printChar(char c)
{
	interrupt(0x10, 0xe * 256 + c, 0, 0, 0);
}

/* readString implementation:
 * Reads keystrokes one at a time via BIOS interrupt 0x16, echoes visible
 * typing to the screen with printChar(), safely processes Backspace (0x8),
 * and stops on Enter (0xd), terminating the buffer with 0xd, 0xa, and 0x0. */
void readString(char* line)
{
	/* bcc enforces early C syntax: all local variables must be declared at
	 * the very top of the function block before any executable statements. */
	int i;  /* Tracks the current write position in the line array */
	char c; /* Holds the ASCII code of the key most recently pressed */

	i = 0;

	/* Keep reading keys until Enter (0xd) triggers a return */
	while (1)
	{
		/* Trigger BIOS keyboard interrupt 0x16 with AX = 0 (AH = 0 waits
		 * for a keypress and returns its ASCII value in AL). The assembly
		 * _interrupt routine zeroes AH before returning, so c receives AL. */
		c = interrupt(0x16, 0, 0, 0, 0);

		if (c == 0xd) /* User pressed Enter (ASCII Carriage Return) */
		{
			/* Echo both Carriage Return (0xd) and Line Feed (0xa) so the
			 * BIOS cursor moves back to column 0 and down to the next line. */
			printChar(0xd);
			printChar(0xa);

			/* Store 0xd, 0xa, and the null terminator (0x0) at the end of
			 * the array so printString() knows where to stop and outputs a
			 * clean line break when echoing the string back. */
			line[i] = 0xd;
			line[i + 1] = 0xa;
			line[i + 2] = 0x0;

			return;
		}
		else if (c == 0x8) /* User pressed Backspace (ASCII 0x8) */
		{
			/* Only process Backspace if at least one character is stored.
			 * This prevents two bugs: decrementing i below 0 (writing into
			 * invalid memory) and visually erasing prompt text on screen.*/
			if (i > 0)
			{
				i--;            /* Discard the previous character in the array */
				printChar(0x8); /* Move cursor left onto the character to erase */
				printChar(' '); /* Overwrite it with a blank space on screen */
				printChar(0x8); /* Move cursor left again into the cleared slot */
			}
		}
		else /* Any regular character */
		{
			/* Bounds guard for an 80-byte buffer (indices 0 through 79).
			 * Capping typed characters at index 76 reserves slots 77, 78,
			 * and 79 for 0xd, 0xa, and 0x0 so the array can never overflow. */
			if (i < 77)
			{
				line[i] = c;  /* Save the typed character into the buffer */
				printChar(c); /* Echo it to the screen via BIOS int 0x10 */
				i++;          /* Advance to the next free slot */
			}
		}
	}
}

/* readSector implementation:
 * Uses BIOS disk interrupt 0x13 to read a single 512-byte sector from
 * Hard Disk C into the caller's buffer array. */
void readSector(char* buffer, int sector)
{
	/* bcc requires all local variable declarations at the top of the function */
	int ah; /* BIOS function code: 2 = read sector */
	int al; /* Number of sectors to read: 1 */
	int ch; /* Track (cylinder) number: 0 for our disk */
	int cl; /* Relative sector number: sector + 1 (BIOS sectors start at 1) */
	int dh; /* Head number: 0 for our disk */
	int dl; /* Device number: 0x80 = Hard Disk C */
	int ax; /* Combined 16-bit AX register (AH in high byte, AL in low byte) */
	int cx; /* Combined 16-bit CX register (CH in high byte, CL in low byte) */
	int dx; /* Combined 16-bit DX register (DH in high byte, DL in low byte) */

	ah = 2;
	al = 1;
	ch = 0;
	cl = sector + 1;
	dh = 0;
	dl = 0x80;

	/* Pack each 8-bit register pair into its 16-bit register (high * 256 + low) */
	ax = ah * 256 + al;
	cx = ch * 256 + cl;
	dx = dh * 256 + dl;

	/* Invoke BIOS interrupt 0x13; buffer address is passed in BX */
	interrupt(0x13, ax, buffer, cx, dx);
}

/* handleInterrupt21 implementation:
 * System call dispatcher invoked by _interrupt21ServiceRoutine in kernel.asm.
 * Reads the service number in ax and routes to the matching kernel function:
 *   ax == 0 : printString  (bx = address of null-terminated string)
 *   ax == 1 : readString   (bx = address of 80+ byte input buffer)
 *   ax == 2 : readSector   (bx = address of 512+ byte buffer, cx = sector #)
 *   ax == 3 : readFile     (bx = filename, cx = buffer, dx = &sectorsRead)
 *   ax == 4 : executeProgram (bx = address of program name string)
 *   ax == 5 : terminate      (terminates the current user program)
 *   ax == 6 : writeSector   (bx = address of 512+ byte buffer , cx = sector # )
 *   ax == 7 : deleteFile     (bx = address of filename string)
 *   ax == 8 : writeFile      (bx = buffer, cx = filename, dx = # of sectors)
 *   ax >= 9 : prints an error message for unsupported service numbers */
void handleInterrupt21(int ax, int bx, int cx, int dx)
{
	if (ax == 0)
	{
		/* Cast int bx to char* to match the printString prototype in bcc */
		printString((char*)bx);
	}
	else if (ax == 1)
	{
		/* Read a line from the keyboard into the buffer address in bx */
		readString((char*)bx);
	}
	else if (ax == 2)
	{
		/* Read disk sector cx into the 512-byte buffer address in bx */
		readSector((char*)bx, cx);
	}
	else if (ax == 3)
	{
		/* Search directory for filename bx and load sectors into buffer cx */
		readFile((char*)bx, (char*)cx, (int*)dx);
	}
	else if (ax == 4)
	{
		/* Load program bx into segment 0x2000 and transfer execution */
		executeProgram((char*)bx);
	}
	else if (ax == 5)
	{
		/* Terminate current user program and reload the shell */
		terminate();
	}
	else if (ax == 6)
	{
		/* Write the 512-byte buffer at address bx to disk sector cx */
		writeSector((char*)bx, cx);
	}
	else if (ax == 7)
	{
		/* Delete the file named at address bx from Directory and Disk Map */
		deleteFile((char*)bx);
	}
	else if (ax == 8)
	{
		/* Write dx sectors from buffer bx to disk under filename cx */
		writeFile((char*)bx, (char*)cx, dx);
	}
	else
	{
		/* Handles ax >= 9 (and any invalid negative service codes) */
		printString("Error: invalid interrupt 0x21 call");
	}
}

/* readFile implementation:
 * Searches the Directory at sector 2 (16 entries of 32 bytes each) for a
 * 6-character match with filename. If found, loads each listed sector into
 * buffer (advancing buffer by 512 bytes per sector) and records the count in
 * *sectorsRead. If not found, sets *sectorsRead to 0 and returns. */
void readFile(char* filename, char* buffer, int* sectorsRead)
{
	/* bcc requires all local variable declarations at the top of the function */
	char dir[512];
	int fileentry;
	int i;
	int match;
	int sector;

	/* Default to 0 sectors read in case the file is not found */
	*sectorsRead = 0;

	/* Load the Directory (sector 2) into dir */
	readSector(dir, 2);

	/* Step through all 16 directory entries (32 bytes per entry = 512 bytes) */
	for (fileentry = 0; fileentry < 512; fileentry = fileentry + 32)
	{
		/* Skip empty directory slots (first byte == 0) */
		if (dir[fileentry] == 0)
		{
			continue;
		}

		/* Compare up to 6 filename characters against bytes 0..5 of the entry */
		match = 1;
		for (i = 0; i < 6; i++)
		{
			if (filename[i] != dir[fileentry + i])
			{
				match = 0;
				break;
			}
			/* Stop early if both strings reach their null terminator before 6 chars */
			if (filename[i] == 0)
			{
				break;
			}
		}

		/* If all characters matched, read the file's sectors (bytes 6..31) */
		if (match == 1)
		{
			for (i = 6; i < 32; i++)
			{
				/* Mask with 0xff so bcc signed chars >= 128 stay positive */
				sector = dir[fileentry + i] & 0xff;
				if (sector == 0)
				{
					break;
				}
				readSector(buffer, sector);
				buffer = buffer + 512;
				*sectorsRead = *sectorsRead + 1;
			}
			return;
		}
	}
}

/* executeProgram implementation:
 * Reads the binary named by 'name' from disk into a local buffer, copies its
 * loaded bytes into segment 0x2000 starting at offset 0x0000 via putInMemory,
 * and calls launchProgram(0x2000) to transfer execution to the user program. */
void executeProgram(char* name)
{
	/* bcc requires all local variable declarations at the top of the function */
	char buffer[13312];
	int sectorsRead;
	int i;

	/* Load the program file into buffer */
	readFile(name, buffer, &sectorsRead);

	/* Transfer and launch only if the file was found on disk */
	if (sectorsRead > 0)
	{
		for (i = 0; i < sectorsRead * 512; i++)
		{
			putInMemory(0x2000, i, buffer[i]);
		}

		launchProgram(0x2000);
	}
}

/* terminate implementation:
 * Reloads and executes the shell when a user program calls syscall(5).
 * Builds "shell" in a local array so it does not depend on data memory
 * belonging to the exiting user program. */
void terminate()
{
	/* bcc requires all local variable declarations at the top of the function */
	char shellname[6];

	shellname[0] = 's';
	shellname[1] = 'h';
	shellname[2] = 'e';
	shellname[3] = 'l';
	shellname[4] = 'l';
	shellname[5] = '\0';

	executeProgram(shellname);
}

/* writeSector implementation:
 * Uses BIOS disk interrupt 0x13 (AH = 3) to write a single 512-byte sector
 * from the caller's buffer array onto Hard Disk C. */
void writeSector(char* buffer, int sector)
{
	/* bcc requires all local variable declarations at the top of the function */
	int ah; /* BIOS function code: 3 = write sector */
	int al; /* Number of sectors to write: 1 */
	int ch; /* Track (cylinder) number: 0 for our disk */
	int cl; /* Relative sector number: sector + 1 (BIOS sectors start at 1) */
	int dh; /* Head number: 0 for our disk */
	int dl; /* Device number: 0x80 = Hard Disk C */
	int ax; /* Combined 16-bit AX register (AH in high byte, AL in low byte) */
	int cx; /* Combined 16-bit CX register (CH in high byte, CL in low byte) */
	int dx; /* Combined 16-bit DX register (DH in high byte, DL in low byte) */

	ah = 3;
	al = 1;
	ch = 0;
	cl = sector + 1;
	dh = 0;
	dl = 0x80;

	/* Pack each 8-bit register pair into its 16-bit register (high * 256 + low) */
	ax = ah * 256 + al;
	cx = ch * 256 + cl;
	dx = dh * 256 + dl;

	/* Invoke BIOS interrupt 0x13; source buffer address is passed in BX */
	interrupt(0x13, ax, buffer, cx, dx);
}

/* deleteFile implementation:
 * Loads the Disk Map (sector 1) and Directory (sector 2), searches for a
 * 6-character match with filename, sets the first byte of the matching
 * directory entry to '\0', frees each listed sector in map[], and writes
 * both updated sectors back to diskc.img. */
void deleteFile(char* filename)
{
	/* bcc requires all local variable declarations at the top of the function */
	char dir[512];
	char map[512];
	int fileentry;
	int i;
	int match;
	int sector;

	/* Step 1: Load the Disk Map (sector 1) and Directory (sector 2) */
	readSector(map, 1);
	readSector(dir, 2);

	/* Step 2: Search all 16 directory entries (32 bytes per entry) */
	for (fileentry = 0; fileentry < 512; fileentry = fileentry + 32)
	{
		/* Skip empty or already deleted directory slots */
		if (dir[fileentry] == 0)
		{
			continue;
		}

		/* Compare up to 6 filename characters against bytes 0..5 of the entry */
		match = 1;
		for (i = 0; i < 6; i++)
		{
			if (filename[i] != dir[fileentry + i])
			{
				match = 0;
				break;
			}
			/* Stop early if both strings hit their null terminator before 6 chars */
			if (filename[i] == 0)
			{
				break;
			}
		}

		/* If found, mark deleted, free its sectors in the Map, and save to disk */
		if (match == 1)
		{
			/* Step 3: Set the first byte of the filename to '\0' */
			dir[fileentry] = 0x0;

			/* Step 4: Set each sector's corresponding Map byte to 0 */
			for (i = 6; i < 32; i++)
			{
				/* Mask with 0xff so bcc signed chars >= 128 stay positive */
				sector = dir[fileentry + i] & 0xff;
				if (sector == 0)
				{
					break;
				}
				map[sector] = 0x0;
			}

			/* Step 5: Write updated Map (sector 1) and Directory (sector 2) back */
			writeSector(map, 1);
			writeSector(dir, 2);
			return;
		}
	}
}

/* writeFile implementation (Project D, Step 4):
 * Allocates a free Directory entry and numberOfSectors free Map sectors
 * (starting at sector 3), writes 512-byte chunks from buffer to those sectors,
 * zeros any unused sector slots in the Directory entry, and saves the updated
 * Map (sector 1) and Directory (sector 2) back to diskc.img.
 *
 * TODO (Future API Cleanup):
 * - Parameter order currently follows the Project D AX = 8 specification
 *   (buffer, filename, numberOfSectors), which is reversed relative to
 *   readFile(filename, buffer, &sectorsRead). Standardize readFile and
 *   writeFile to share a consistent argument order (target filename first,
 *   data buffer second, sector count third) in a future revision.
 * - Audit other kernel functions and interrupt 0x21 services (such as
 *   readSector/writeSector, deleteFile, and status/error returns) to align
 *   with modern, consistent API design practices. */
void writeFile(char* buffer, char* filename, int numberOfSectors)
{
	/* bcc requires all local variable declarations at the top of the function */
	char map[512];
	char dir[512];
	int dirEntry;
	int foundDir;
	int endOfName;
	int i;
	int sector;
	int foundSector;

	/* A 32-byte directory entry holds at most 26 sector numbers (bytes 6..31) */
	if (numberOfSectors > 26)
	{
		numberOfSectors = 26;
	}

	/* Step 1: Load the Disk Map (sector 1) and Directory (sector 2) */
	readSector(map, 1);
	readSector(dir, 2);

	/* Step 2: Find a free directory entry (first byte == '\0') */
	foundDir = 0;
	for (dirEntry = 0; dirEntry < 512; dirEntry = dirEntry + 32)
	{
		if (dir[dirEntry] == 0x0)
		{
			foundDir = 1;
			break;
		}
	}

	/* Return without modifying disk if the Directory is full */
	if (foundDir == 0)
	{
		return;
	}

	/* Step 3: Copy up to 6 bytes of filename and pad remaining bytes with '\0' */
	endOfName = 0;
	for (i = 0; i < 6; i++)
	{
		if (endOfName == 0 && filename[i] == 0x0)
		{
			endOfName = 1;
		}

		if (endOfName == 1)
		{
			dir[dirEntry + i] = 0x0;
		}
		else
		{
			dir[dirEntry + i] = filename[i];
		}
	}

	/* Steps 4-7: Allocate and write each sector of the file */
	for (i = 0; i < numberOfSectors; i++)
	{
		/* Step 4: Find a free sector in Map starting at 3 (max 255 for 1-byte entries) */
		foundSector = 0;
		for (sector = 3; sector < 256; sector++)
		{
			if (map[sector] == 0x0)
			{
				foundSector = 1;
				break;
			}
		}

		/* Return without committing Map/Directory if no free sectors remain */
		if (foundSector == 0)
		{
			return;
		}

		/* Step 5: Mark the sector as used (0xFF) in the Map */
		map[sector] = 0xFF;

		/* Step 6: Record the sector number in the file's Directory entry */
		dir[dirEntry + 6 + i] = sector;

		/* Step 7: Write 512 bytes from buffer to the allocated sector */
		writeSector(buffer, sector);
		buffer = buffer + 512;
	}

	/* Step 8: Zero out any remaining unused sector slots in the Directory entry */
	for (i = numberOfSectors; i < 26; i++)
	{
		dir[dirEntry + 6 + i] = 0x0;
	}

	/* Step 9: Write the updated Map (sector 1) and Directory (sector 2) back to disk */
	writeSector(map, 1);
	writeSector(dir, 2);
}

