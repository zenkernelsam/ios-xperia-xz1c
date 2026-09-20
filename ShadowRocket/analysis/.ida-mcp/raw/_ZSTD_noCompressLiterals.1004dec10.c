// _ZSTD_noCompressLiterals @ 0x1004dec10
size_t __fastcall ZSTD_noCompressLiterals(_DWORD *a1, size_t a2, void *__src, size_t __n)
{
  __int64 v4; // x8
  size_t v5; // x19

  if ( __n <= 0x1F )
    LODWORD(v4) = 1;
  else
    LODWORD(v4) = 2;
  if ( __n <= 0xFFF )
    v4 = (unsigned int)v4;
  else
    v4 = (unsigned int)(v4 + 1);
  v5 = v4 + __n;
  if ( v4 + __n > a2 )
    return -70;
  if ( (_DWORD)v4 == 3 )
  {
    *a1 = (16 * __n) | 0xC;
  }
  else if ( (_DWORD)v4 == 2 )
  {
    *(_WORD *)a1 = (16 * __n) | 4;
  }
  else
  {
    *(_BYTE *)a1 = 8 * __n;
  }
  memcpy((char *)a1 + v4, __src, __n);
  return v5;
}
