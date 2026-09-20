// _ZSTD_compressBound @ 0x1004d91d0
__int64 __fastcall ZSTD_compressBound(unsigned __int64 a1)
{
  unsigned __int64 v1; // x8
  unsigned __int64 v2; // x9
  __int64 result; // x0

  if ( a1 > 0xFF00FF00FF00FEFFLL )
    return -72;
  v1 = a1 + (a1 >> 8);
  v2 = (0x20000 - a1) >> 11;
  if ( a1 >= 0x20000 )
    v2 = 0;
  result = v1 + v2;
  if ( !(v1 + v2) )
    return -72;
  return result;
}
