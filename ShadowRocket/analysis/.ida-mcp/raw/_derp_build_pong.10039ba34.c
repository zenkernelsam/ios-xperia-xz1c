// _derp_build_pong @ 0x10039ba34
__int64 __fastcall derp_build_pong(_BYTE *a1, unsigned __int64 a2, void *__src, size_t __n)
{
  __int64 v4; // x20

  if ( __n + 5 > a2 )
    return 0;
  if ( a2 >= 5 )
  {
    *a1 = 19;
    a1[1] = BYTE3(__n);
    a1[2] = BYTE2(__n);
    a1[3] = BYTE1(__n);
    v4 = 5;
    a1[4] = __n;
    if ( !__src )
      return v4;
  }
  else
  {
    v4 = 0;
    if ( !__src )
      return v4;
  }
  if ( __n )
  {
    memcpy(&a1[v4], __src, __n);
    v4 += __n;
  }
  return v4;
}
