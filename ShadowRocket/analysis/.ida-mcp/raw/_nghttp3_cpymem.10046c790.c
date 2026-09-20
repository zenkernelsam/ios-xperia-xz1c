// _nghttp3_cpymem @ 0x10046c790
char *__fastcall nghttp3_cpymem(char *a1, const void *a2, size_t a3)
{
  memcpy(a1, a2, a3);
  return &a1[a3];
}
