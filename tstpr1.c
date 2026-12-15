/* tstpr1.c modified by TC Connors for COMP350 Fall 2026
 * Dr. Margaret Black unknown date
 * Test program 1: prints a message via syscall (AX=0) and hangs.
 */
main()
{
	syscall(0, "tstpr1 is working!\r\n");
	while(1);
}
