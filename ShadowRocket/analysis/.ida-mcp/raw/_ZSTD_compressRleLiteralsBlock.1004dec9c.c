// _ZSTD_compressRleLiteralsBlock @ 0x1004dec9c
__int64 __fastcall ZSTD_compressRleLiteralsBlock(_DWORD *a1, __int64 a2, _BYTE *a3, unsigned __int64 a4)
{
  __int64 v4; // x8

  if ( a4 <= 0x1F )
    v4 = 1;
  else
    v4 = 2;
  if ( a4 > 0xFFF )
    ++v4;
  if ( (_DWORD)v4 == 3 )
  {
    *a1 = (16 * a4) | 0xD;
  }
  else if ( (_DWORD)v4 == 2 )
  {
    *(_WORD *)a1 = (16 * a4) | 5;
  }
  else
  {
    *(_BYTE *)a1 = (8 * a4) | 1;
  }
  *((_BYTE *)a1 + v4) = *a3;
  return (unsigned int)(v4 + 1);
}
