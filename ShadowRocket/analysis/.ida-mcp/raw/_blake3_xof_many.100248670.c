// _blake3_xof_many @ 0x100248670
_DWORD *__fastcall blake3_xof_many(
        _DWORD *result,
        int *a2,
        int a3,
        unsigned __int64 a4,
        int a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v7; // x19
  _DWORD *v13; // x25

  if ( a7 )
  {
    v7 = a7;
    v13 = result;
    do
    {
      result = (_DWORD *)blake3_compress_xof_portable(v13, a2, a3, a4++, a5, a6);
      a6 += 64;
      --v7;
    }
    while ( v7 );
  }
  return result;
}
