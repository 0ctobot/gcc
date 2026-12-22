/* { dg-do run } */
/* { dg-require-effective-target int32plus } */
/* { dg-options "-fdump-tree-crc-details" } */

/* A loop can't be replaced with a CRC computation when one of its statements
   has to run in every iteration, even if that statement follows the exit
   test.  */

int calls, stores[8];
volatile int reg;

__attribute__ ((noipa)) void
call (void)
{
  calls++;
}

__attribute__ ((noipa)) unsigned int
volatile_read (unsigned int crc, unsigned char data)
{
  for (int i = 0; i < 8; i++)
    {
      reg;
      if ((crc ^ data) & 1)
	crc = (crc >> 1) ^ 0xedb88320U;
      else
	crc >>= 1;
      data >>= 1;
    }
  return crc;
}

__attribute__ ((noipa)) unsigned int
volatile_read_after_exit_test (unsigned int crc, unsigned char data)
{
  int i = 0;
  do
    {
      if ((crc ^ data) & 1)
	crc = (crc >> 1) ^ 0xedb88320U;
      else
	crc >>= 1;
      data >>= 1;
    }
  while (++i < 8 && (reg, 1));
  return crc;
}

__attribute__ ((noipa)) unsigned int
call_after_exit_test (unsigned int crc, unsigned char data)
{
  int i = 0;
  do
    {
      if ((crc ^ data) & 1)
	crc = (crc >> 1) ^ 0xedb88320U;
      else
	crc >>= 1;
      data >>= 1;
    }
  while (++i < 8 && (call (), 1));
  return crc;
}

__attribute__ ((noipa)) unsigned int
store_after_exit_test (unsigned int crc, unsigned char data)
{
  int i = 0;
  do
    {
      if ((crc ^ data) & 1)
	crc = (crc >> 1) ^ 0xedb88320U;
      else
	crc >>= 1;
      data >>= 1;
    }
  while (++i < 8 && (stores[i] = 1));
  return crc;
}

__attribute__ ((noipa)) unsigned int
asm_after_exit_test (unsigned int crc, unsigned char data)
{
  int i = 0;
  do
    {
      if ((crc ^ data) & 1)
	crc = (crc >> 1) ^ 0xedb88320U;
      else
	crc >>= 1;
      data >>= 1;
    }
  while (++i < 8 && ({ asm volatile (""); 1; }));
  return crc;
}

int
main (void)
{
  if (volatile_read (0, 1) != 0x77073096U
      || volatile_read_after_exit_test (0, 1) != 0x77073096U
      || call_after_exit_test (0, 1) != 0x77073096U
      || store_after_exit_test (0, 1) != 0x77073096U
      || asm_after_exit_test (0, 1) != 0x77073096U)
    __builtin_abort ();
  if (calls != 7)
    __builtin_abort ();
  for (int i = 1; i < 8; i++)
    if (stores[i] != 1)
      __builtin_abort ();
  return 0;
}

/* { dg-final { scan-tree-dump-not "calculates CRC!" "crc" { target { no-opts "-O0" "-O1" "-flto" } } } } */
