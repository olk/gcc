/* This file is a part of split-stack-7.c and split-stack-8.c.  Its GOT is full,
   because it contains the addresses of all elements of the array.  So the
   linker creates another GOT for the next files, which are the libraries.  */
/* { dg-do compile } */
/* { dg-options "" } */

long data[8192] __attribute__ ((used));

__asm__ (
"	.text\n"
"	i = 0\n"
"	.rept	8192\n"
"	ldq	$0, data+i($29)		!literal\n"
"	i = i + 8\n"
"	.endr\n"
);
