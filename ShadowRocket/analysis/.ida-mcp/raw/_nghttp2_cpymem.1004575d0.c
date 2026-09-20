// _nghttp2_cpymem @ 0x1004575d0
char *__fastcall nghttp2_cpymem(char *__dst, const void *a2, size_t a3)
{
  char *v3; // x19

  v3 = __dst;
  if ( a3 )
  {
    memcpy(__dst, a2, a3);
    v3 += a3;
  }
  return v3;
}
