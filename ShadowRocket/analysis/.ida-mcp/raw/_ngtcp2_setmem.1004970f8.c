// _ngtcp2_setmem @ 0x1004970f8
char *__fastcall ngtcp2_setmem(char *a1, int a2, size_t a3)
{
  memset(a1, a2, a3);
  return &a1[a3];
}
