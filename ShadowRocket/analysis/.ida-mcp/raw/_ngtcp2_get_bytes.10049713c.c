// _ngtcp2_get_bytes @ 0x10049713c
char *__fastcall ngtcp2_get_bytes(void *a1, char *a2, size_t a3)
{
  memcpy(a1, a2, a3);
  return &a2[a3];
}
