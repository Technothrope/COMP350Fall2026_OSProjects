/* tstpr2.c modified by TC Connors for COMP350 Fall 2026
 * Dr. Margaret Black, unknown date
 * Test program 2: prints a message via syscall (AX=0) and calls terminate (AX=5).
 */
main()
{
	syscall(0, "tstpr2 is working!\r\n");
	syscall(5);
	while(1);
}
