// _HUF_readStats_wksp @ 0x1004cfca4
__int64 __fastcall HUF_readStats_wksp(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        _DWORD *a4,
        _DWORD *a5,
        char *a6,
        unsigned __int64 a7,
        __int64 a8,
        __int64 a9)
{
  unsigned __int64 v13; // x23
  unsigned __int64 v14; // x0
  unsigned __int64 v15; // x9
  __int64 v16; // x8
  unsigned __int64 v17; // x8
  char *v18; // x10
  _BYTE *v19; // x12
  char v20; // t1
  __int64 v21; // x11
  unsigned int v22; // w8
  unsigned int v23; // w12
  unsigned __int64 v24; // x13
  unsigned int v26; // w11
  unsigned int v27; // w11
  unsigned int v28; // w8
  unsigned int v29; // w8
  unsigned int v30; // w10

  if ( !a7 )
    return -72;
  v13 = (unsigned __int8)*a6;
  if ( *a6 < 0 )
  {
    v15 = (v13 - 126) >> 1;
    if ( v15 < a7 )
    {
      v14 = v13 - 127;
      if ( v13 - 127 < a2 )
      {
        if ( v13 != 127 )
        {
          v17 = 0;
          v18 = a6 + 1;
          do
          {
            v19 = (_BYTE *)(a1 + v17);
            *v19 = (unsigned __int8)*v18 >> 4;
            v20 = *v18++;
            v19[1] = v20 & 0xF;
            v17 += 2LL;
          }
          while ( v17 < v14 );
LABEL_12:
          *(_DWORD *)(a3 + 48) = 0;
          *(_OWORD *)(a3 + 16) = 0u;
          *(_OWORD *)(a3 + 32) = 0u;
          *(_OWORD *)a3 = 0u;
          if ( v14 )
          {
            v21 = 0;
            v22 = 0;
            v23 = 1;
            while ( 1 )
            {
              v24 = *(unsigned __int8 *)(a1 + v21);
              if ( v24 > 0xC )
                break;
              ++*(_DWORD *)(a3 + 4 * v24);
              v22 += 1 << *(_BYTE *)(a1 + v21) >> 1;
              v21 = v23;
              if ( v14 <= v23++ )
              {
                if ( v22 - 4096 < 0xFFFFF001 )
                  return -20;
                v26 = __clz(v22);
                *a5 = 32 - v26;
                v27 = (1 << -(char)v26) - v22;
                v28 = __clz(v27);
                if ( 0x80000000 >> v28 != v27 )
                  return -20;
                v29 = 32 - v28;
                *(_BYTE *)(a1 + v14) = v29;
                ++*(_DWORD *)(a3 + 4LL * v29);
                v30 = *(_DWORD *)(a3 + 4);
                v16 = -20;
                if ( v30 >= 2 && (v30 & 1) == 0 )
                {
                  *a4 = v14 + 1;
                  return v15 + 1;
                }
                return v16;
              }
            }
          }
          return -20;
        }
        *(_DWORD *)(a3 + 48) = 0;
        *(_OWORD *)(a3 + 16) = 0u;
        *(_OWORD *)(a3 + 32) = 0u;
        *(_OWORD *)a3 = 0u;
      }
      return -20;
    }
  }
  else if ( v13 < a7 )
  {
    v14 = FSE_decompress_wksp_bmi2(a1, a2 - 1, a6 + 1, (unsigned __int8)*a6, 6, a8, a9, 0);
    v15 = v13;
    v16 = v14;
    if ( v14 > 0xFFFFFFFFFFFFFF88LL )
      return v16;
    goto LABEL_12;
  }
  return -72;
}
