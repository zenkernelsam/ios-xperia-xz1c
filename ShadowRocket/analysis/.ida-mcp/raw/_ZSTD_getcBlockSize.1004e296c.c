// _ZSTD_getcBlockSize @ 0x1004e296c
__int64 __fastcall ZSTD_getcBlockSize(unsigned __int16 *a1, unsigned __int64 a2, _DWORD *a3)
{
  __int64 result; // x0
  unsigned __int64 v4; // x9
  unsigned __int64 v5; // x8

  if ( a2 < 3 )
    return -72;
  v4 = *a1;
  v5 = (v4 & 0xFFF8 | (*((unsigned __int8 *)a1 + 2) << 16)) >> 3;
  result = (v4 >> 1) & 3;
  *a3 = result;
  a3[1] = v4 & 1;
  a3[2] = v5;
  if ( (_DWORD)result != 1 )
  {
    if ( (_DWORD)result == 3 )
      return -20;
    else
      return v5;
  }
  return result;
}
