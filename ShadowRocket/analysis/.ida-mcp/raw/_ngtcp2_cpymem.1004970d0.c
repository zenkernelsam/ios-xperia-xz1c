// _ngtcp2_cpymem @ 0x1004970d0
char *__fastcall ngtcp2_cpymem(char *a1, const void *a2, size_t a3)
{
  memcpy(a1, a2, a3);
  return &a1[a3];
}
