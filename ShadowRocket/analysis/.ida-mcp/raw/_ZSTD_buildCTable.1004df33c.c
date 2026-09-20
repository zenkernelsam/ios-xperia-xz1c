// _ZSTD_buildCTable @ 0x1004df33c
__int64 __fastcall ZSTD_buildCTable(
        _BYTE *a1,
        __int64 a2,
        _WORD *__dst,
        unsigned int a4,
        int a5,
        unsigned int *a6,
        __int64 a7,
        _BYTE *a8,
        __int64 a9,
        unsigned __int16 *a10,
        int a11,
        int a12,
        const void *a13,
        size_t a14,
        __int16 *a15,
        unsigned __int64 a16)
{
  unsigned __int64 v21; // x22
  unsigned __int64 v22; // x0
  unsigned __int64 v23; // x0
  unsigned __int64 v25; // x22
  unsigned int v26; // w25
  __int64 v27; // x8
  unsigned int v28; // w9
  unsigned __int64 v29; // x0

  v21 = -1;
  if ( a5 > 1 )
  {
    if ( a5 == 2 )
    {
      v25 = a9;
      v26 = FSE_optimalTableLog(a4, a9, a7);
      v27 = (unsigned __int8)a8[a9 - 1];
      v28 = a6[v27];
      if ( v28 >= 2 )
      {
        a6[v27] = v28 - 1;
        v25 = a9 - 1;
      }
      v22 = FSE_normalizeCount(a15, v26, a6, v25, a7, v25 > 0x7FF);
      if ( v22 > 0xFFFFFFFFFFFFFF88LL )
        return v22;
      v21 = FSE_writeNCount((__int64)a1, a2, (__int64)a15, a7, v26);
      if ( v21 <= 0xFFFFFFFFFFFFFF88LL )
      {
        v29 = FSE_buildCTable_wksp(__dst, (unsigned __int16 *)a15, a7, v26, a15 + 54, 0x474u);
        if ( v29 >= 0xFFFFFFFFFFFFFF89LL )
          return v29;
      }
    }
    else if ( a5 == 3 )
    {
      memcpy(__dst, a13, a14);
      return 0;
    }
  }
  else
  {
    if ( a5 )
    {
      if ( a5 != 1 )
        return v21;
      v22 = FSE_buildCTable_rle((__int64)__dst, (unsigned __int8)a7);
      if ( v22 <= 0xFFFFFFFFFFFFFF88LL )
      {
        if ( !a2 )
          return -70;
        *a1 = *a8;
        return 1;
      }
      return v22;
    }
    v23 = FSE_buildCTable_wksp(__dst, a10, a12, a11, a15, a16);
    if ( v23 >= 0xFFFFFFFFFFFFFF89LL )
      return v23;
    else
      return 0;
  }
  return v21;
}
