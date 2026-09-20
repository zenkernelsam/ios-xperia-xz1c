// _wa_sudoku_obfs_decode_packed @ 0x1004bf91c
__int64 __fastcall wa_sudoku_obfs_decode_packed(
        __int64 *a1,
        __int64 a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        void *a9,
        unsigned __int8 *a10)
{
  __int64 v11; // x21
  __int64 v12; // x22
  bool v13; // zf
  __int64 v15; // x24
  unsigned __int64 v16; // x22
  int v17; // w25
  __int64 v18; // x23
  unsigned __int64 v19; // x9
  unsigned __int8 *v20; // x10
  __int64 v21; // x13
  __int64 v22; // x14
  unsigned int v23; // t1
  rsize_t v25; // x1
  unsigned __int8 *v26; // x8
  __int64 v27; // x14
  unsigned int v28; // t1
  char v29; // w14
  __int64 v30; // x8
  void *v31; // [xsp+0h] [xbp-50h] BYREF
  unsigned __int8 *v32; // [xsp+8h] [xbp-48h] BYREF

  if ( !a1 || !*a1 )
    return 0;
  v11 = a3;
  v12 = 0;
  if ( a3 )
    v13 = a2 == 0;
  else
    v13 = 0;
  if ( v13 || !a4 )
    return v12;
  if ( !(unsigned int)sub_1004BA52C(a2, a3, a4, &v32, &v31) )
    return 0;
  v15 = *a1;
  v16 = a1[3];
  v17 = *((_DWORD *)a1 + 8);
  v18 = *a4;
  v19 = 0;
  if ( v11 )
  {
    v20 = v32;
    v21 = v11;
    do
    {
      v23 = *v20++;
      v22 = v23;
      if ( *(_BYTE *)(v15 + 20873 + v23) )
      {
        if ( !*(_BYTE *)(v15 + 21449 + v22) )
          goto LABEL_17;
        ++v19;
      }
      --v21;
    }
    while ( v21 );
    if ( v19 > ~(__int64)v17 / 6uLL )
      goto LABEL_17;
  }
  if ( (unsigned int)sudoku_buf_ensure(a4, (v17 + 6 * v19) >> 3) )
  {
LABEL_17:
    v12 = 0;
    goto LABEL_40;
  }
  v25 = 0;
  if ( !v11 )
  {
LABEL_34:
    a1[3] = v16;
    *((_DWORD *)a1 + 8) = v17;
    v18 += v25;
    v12 = 1;
    goto LABEL_39;
  }
  v26 = v32;
  while ( 1 )
  {
    v28 = *v26++;
    v27 = v28;
    if ( !*(_BYTE *)(v15 + 20873 + v28) )
    {
      if ( (_DWORD)v27 == *(unsigned __int8 *)(v15 + 20538) )
      {
        v17 = 0;
        v16 = 0;
      }
      goto LABEL_33;
    }
    if ( !*(_BYTE *)(v15 + 21449 + v27) )
      break;
    v16 = *(unsigned __int8 *)(v15 + 21193 + v27) | (v16 << 6);
    v29 = v17 - 2;
    if ( v17 < 2 )
    {
      v17 += 6;
    }
    else
    {
      *(_BYTE *)(a4[2] + v18 + v25++) = v16 >> v29;
      if ( v17 == 2 )
        v16 = 0;
      else
        v16 &= ~(-1LL << v29);
      v17 -= 2;
    }
LABEL_33:
    if ( !--v11 )
      goto LABEL_34;
  }
  if ( v25 )
  {
    v30 = a4[2];
    if ( v30 )
      sodium_memzero(v30 + v18, v25);
  }
  v12 = 0;
LABEL_39:
  *a4 = v18;
LABEL_40:
  free(v31);
  return v12;
}
