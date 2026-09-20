// _ZSTD_selectEncodingType @ 0x1004df0f0
__int64 __fastcall ZSTD_selectEncodingType(
        _DWORD *a1,
        unsigned int *a2,
        __int64 a3,
        unsigned __int64 a4,
        unsigned __int64 a5,
        unsigned int a6,
        unsigned __int16 *a7,
        unsigned __int16 *a8,
        char a9,
        int a10,
        unsigned int a11)
{
  unsigned int *v17; // x21
  unsigned __int64 v18; // x8
  __int64 v19; // x10
  unsigned int *v20; // x12
  __int16 v21; // w13
  int v22; // t1
  int v23; // t1
  unsigned __int64 v24; // x26
  unsigned __int64 v25; // x23
  unsigned int v26; // w24
  unsigned __int64 v27; // x0
  unsigned int v28; // w8
  __int64 v29; // x9
  unsigned int v30; // w10
  unsigned int v31; // t1
  unsigned __int64 v32; // x11
  __int64 v34; // x11
  unsigned __int64 v35; // x8
  __int16 v36[53]; // [xsp+Eh] [xbp-2C2h] BYREF
  _BYTE v37[512]; // [xsp+78h] [xbp-258h] BYREF

  if ( a4 != a5 )
  {
    if ( a11 > 3 )
    {
      v17 = a2;
      if ( a10 )
      {
        v18 = 0;
        if ( (unsigned int)(a3 + 1) > 1 )
          v19 = (unsigned int)(a3 + 1);
        else
          v19 = 1;
        v20 = a2;
        do
        {
          v22 = *a8++;
          v21 = v22;
          if ( v22 == 0xFFFF )
            v21 = 1;
          v23 = *v20++;
          v18 += (unsigned int)(dword_100674B60[v21 << (8 - a9)] * v23);
          --v19;
        }
        while ( v19 );
        v24 = v18 >> 8;
      }
      else
      {
        v24 = -1;
      }
      if ( *a1 )
        v25 = ZSTD_fseBitCost(a7, a2, a3);
      else
        v25 = -1;
      v26 = FSE_optimalTableLog(a6, a5, a3);
      v27 = FSE_normalizeCount(v36, v26, v17, a5, a3, a5 > 0x7FF);
      if ( v27 <= 0xFFFFFFFFFFFFFF88LL )
        v27 = FSE_writeNCount((__int64)v37, 512, (__int64)v36, a3, v26);
      v28 = 0;
      if ( (unsigned int)(a3 + 1) > 1 )
        v29 = (unsigned int)(a3 + 1);
      else
        v29 = 1;
      do
      {
        v31 = *v17++;
        v30 = v31;
        v32 = v31 << 8;
        if ( v32 >= a5 || v30 == 0 )
          v34 = v32 / a5;
        else
          v34 = 1;
        v28 += dword_100674B60[v34] * v30;
        --v29;
      }
      while ( v29 );
      v35 = (v28 >> 8) + 8 * v27;
      if ( v24 <= v25 && v24 <= v35 )
        goto LABEL_42;
      if ( v25 <= v35 )
        return 3;
    }
    else if ( a10 )
    {
      if ( a5 > 0x3E7 || *a1 != 2 )
      {
        if ( a5 >= (unsigned __int64)(10 - a11) << a9 >> 3 && a5 >> (a9 - 1) <= a4 )
          goto LABEL_44;
LABEL_42:
        *a1 = 0;
        return 0;
      }
      return 3;
    }
LABEL_44:
    *a1 = 1;
    return 2;
  }
  *a1 = 0;
  return a4 > 2 || a10 == 0;
}
