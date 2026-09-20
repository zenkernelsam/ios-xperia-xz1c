// _nghttp3_unreachable_fail @ 0x10046e1dc
void __fastcall __noreturn nghttp3_unreachable_fail(const char *a1, int a2, const char *a3)
{
  int v6; // w0
  size_t v7; // x23
  char *v8; // x0
  char *v9; // x19
  unsigned int v10; // w0
  size_t v11; // x20

  v6 = snprintf(0, 0, "%s:%d %s: Unreachable.\n", a1, a2, a3);
  if ( (v6 & 0x80000000) == 0 )
  {
    v7 = (unsigned int)(v6 + 1);
    v8 = (char *)malloc(v7);
    if ( v8 )
    {
      v9 = v8;
      v10 = snprintf(v8, v7, "%s:%d %s: Unreachable.\n", a1, a2, a3);
      if ( (v10 & 0x80000000) == 0 )
      {
        v11 = v10;
        while ( write(2, v9, v11) == -1 && *__error() == 4 )
          ;
        free(v9);
      }
    }
  }
  abort();
}
