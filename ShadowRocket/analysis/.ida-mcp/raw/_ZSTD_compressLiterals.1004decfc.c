// _ZSTD_compressLiterals @ 0x1004decfc
__int64 __fastcall ZSTD_compressLiterals(
        _DWORD *a1,
        size_t a2,
        unsigned __int8 *a3,
        size_t a4,
        int a5,
        int a6,
        void *__src,
        void *__dst,
        unsigned int a9,
        int a10,
        int a11)
{
  __int64 v17; // x8
  unsigned __int64 v18; // x22
  _DWORD *v19; // x0
  size_t v20; // x1
  unsigned __int8 *v21; // x2
  int v22; // w8
  char v23; // w9
  unsigned __int64 v24; // x9
  size_t v26; // x1
  _DWORD *v27; // x14
  const void *v28; // x26
  unsigned __int64 v29; // x21
  size_t v30; // x24
  char v31; // w19
  _BOOL4 v34; // w28
  __int64 (__fastcall *v35)(int, int, int, int, int, int, int, __int64, __int64, __int64, int); // x8
  _DWORD *v36; // x23
  _DWORD *v37; // x25
  char *v38; // x0
  unsigned __int8 *v39; // x22
  unsigned __int64 v40; // x0
  int v41; // w8
  size_t v42; // x11
  unsigned __int8 *v43; // x12
  int v44; // t1
  __int64 v45; // x1
  int v46; // w9
  int v47; // w8
  int v48; // [xsp+2Ch] [xbp-54h]

  v17 = 3;
  if ( a4 > 0x3FF )
    v17 = 4;
  if ( (a4 & 0xFFFFFFFFFFFFC000LL) != 0 )
    v18 = v17 + 1;
  else
    v18 = v17;
  memcpy(__dst, __src, 0x810u);
  if ( a10 )
  {
    v19 = a1;
    v20 = a2;
    v21 = a3;
    return ZSTD_noCompressLiterals(v19, v20, v21, a4);
  }
  v21 = a3;
  v19 = a1;
  v22 = *((_DWORD *)__src + 514);
  v23 = 9 - a9;
  if ( (int)(9 - a9) >= 3 )
    v23 = 3;
  v24 = 8LL << v23;
  if ( v22 == 2 )
    v24 = 6;
  if ( v24 > a4 )
  {
    v20 = a2;
    return ZSTD_noCompressLiterals(v19, v20, v21, a4);
  }
  v26 = a2 - v18;
  if ( a2 <= v18 )
    return -70;
  v27 = __dst;
  v28 = __src;
  v29 = v18;
  v30 = a2;
  if ( a9 <= 7 )
    v31 = 6;
  else
    v31 = a9 - 1;
  v48 = v22;
  v34 = v22 == 2 && v18 == 3 || a4 < 0x100;
  v35 = HUF_compress1X_repeat;
  v36 = v27;
  if ( !v34 )
    v35 = HUF_compress4X_repeat;
  v37 = v19;
  v38 = (char *)v19 + v18;
  v39 = v21;
  v40 = ((__int64 (__fastcall *)(char *, size_t))v35)(v38, v26);
  if ( v48 )
    v41 = 3;
  else
    v41 = 2;
  if ( v40 - 1 > 0xFFFFFFFFFFFFFF87LL || v40 >= a4 - (a4 >> v31) - 2 )
  {
    memcpy(v36, v28, 0x810u);
    return ZSTD_noCompressLiterals(v37, v30, v39, a4);
  }
  else
  {
    if ( v40 == 1 )
    {
      if ( a4 > 7 || a4 < 2 )
      {
LABEL_41:
        memcpy(v36, v28, 0x810u);
        return ZSTD_compressRleLiteralsBlock(v37, v45, v39, a4);
      }
      v42 = a4 - 1;
      v43 = v39 + 1;
      while ( 1 )
      {
        v44 = *v43++;
        if ( v44 != *v39 )
          break;
        if ( !--v42 )
          goto LABEL_41;
      }
    }
    if ( !v48 )
      v36[514] = 1;
    if ( v29 == 5 )
    {
      *v37 = (((_DWORD)v40 << 22) + 16 * a4) | v41 | 0xC;
      *((_BYTE *)v37 + 4) = v40 >> 10;
    }
    else if ( v29 == 4 )
    {
      *v37 = (((_DWORD)v40 << 18) + 16 * a4) | v41 | 8;
    }
    else
    {
      if ( v34 )
        v46 = 4;
      else
        v46 = 0;
      v47 = ((v41 | v46 | (16 * a4)) ^ 4) + ((_DWORD)v40 << 14);
      *(_WORD *)v37 = v47;
      *((_BYTE *)v37 + 2) = BYTE2(v47);
    }
    return v40 + v29;
  }
}
