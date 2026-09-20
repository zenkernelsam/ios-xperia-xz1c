// _HUF_optimalTableLog @ 0x1004d3ad0
__int64 __fastcall HUF_optimalTableLog(
        __int64 a1,
        unsigned int a2,
        unsigned int a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        unsigned int *a7,
        char a8)
{
  unsigned int v9; // w24
  unsigned int v15; // w8
  unsigned int *v16; // x9
  __int64 v17; // x10
  unsigned int v19; // w27
  __int64 v20; // x25
  unsigned __int64 v21; // x28
  unsigned __int64 v22; // x0
  unsigned __int64 v23; // x0
  unsigned __int64 v24; // x8
  unsigned __int8 *v25; // x9
  __int64 v26; // x11
  unsigned int *v27; // x10
  unsigned int v28; // w12
  unsigned int v29; // t1
  unsigned int v30; // t1
  unsigned __int64 v31; // x8
  unsigned __int8 *v32; // [xsp+8h] [xbp-68h]
  __int64 v33; // [xsp+10h] [xbp-60h]
  unsigned int v34; // [xsp+1Ch] [xbp-54h]

  v9 = a1;
  if ( (a8 & 2) == 0 )
    return FSE_optimalTableLog_internal(a1, a2, a3, 1);
  v15 = 0;
  if ( a3 != -1 )
  {
    v16 = a7;
    v17 = a3 + 1;
    do
    {
      if ( *v16++ )
        ++v15;
      --v17;
    }
    while ( v17 );
  }
  v19 = 32 - __clz(v15);
  if ( v19 <= (unsigned int)a1 )
  {
    v32 = (unsigned __int8 *)(a6 + 8);
    v33 = a3 + 1;
    v21 = -2;
    v34 = v19;
    v20 = a1;
    while ( 1 )
    {
      v22 = HUF_buildCTable_wksp(a6, a7, a3, v19, a4, a5);
      if ( v22 <= 0xFFFFFFFFFFFFFF88LL )
      {
        if ( v22 < v19 && v19 > v34 )
          return v20;
        v23 = HUF_writeCTable_wksp((_BYTE *)(a4 + 748), a5 - 748, a6, a3, v22, a4, a5);
        if ( v23 <= 0xFFFFFFFFFFFFFF88LL )
        {
          v24 = 0;
          if ( (a3 & 0x80000000) == 0 )
          {
            v25 = v32;
            v26 = v33;
            v27 = a7;
            do
            {
              v29 = *v25;
              v25 += 8;
              v28 = v29;
              v30 = *v27++;
              v24 += v28 * (unsigned __int64)v30;
              --v26;
            }
            while ( v26 );
            v24 >>= 3;
          }
          v31 = v24 + v23;
          if ( v31 > v21 + 1 )
            return v20;
          if ( v31 >= v21 )
          {
            v20 = (unsigned int)v20;
          }
          else
          {
            v21 = v31;
            v20 = v19;
          }
        }
      }
      if ( ++v19 > v9 )
        return v20;
    }
  }
  return a1;
}
