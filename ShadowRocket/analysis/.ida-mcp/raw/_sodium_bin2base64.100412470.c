// _sodium_bin2base64 @ 0x100412470
__int64 __fastcall sodium_bin2base64(__int64 a1, unsigned __int64 a2, __int64 a3, unsigned __int64 a4, unsigned int a5)
{
  unsigned __int64 v7; // x20
  unsigned __int64 v9; // x24
  unsigned int v10; // w25
  unsigned __int64 v11; // x27
  __int64 v12; // x26
  unsigned __int64 v13; // x23
  int v14; // w28
  char v15; // w20
  unsigned __int64 v16; // x24
  char v17; // w0
  unsigned int v18; // w25
  unsigned __int64 v19; // x27
  __int64 v20; // x26
  int v21; // w28
  char v22; // w20
  unsigned __int64 v23; // x24
  unsigned __int64 v24; // x8
  unsigned __int64 v26; // [xsp+0h] [xbp-60h]
  unsigned __int64 v27; // [xsp+8h] [xbp-58h]

  if ( (a5 & 0xFFFFFFF9) != 1 )
    goto LABEL_32;
  v7 = a2;
  v9 = 4 * (a4 / 3);
  if ( a4 % 3 )
  {
    if ( (a5 & 2) != 0 )
      v9 += ((a4 % 3) >> 1) + 2;
    else
      v9 += 4LL;
  }
  if ( v9 >= a2 )
LABEL_32:
    sodium_misuse(a1, a2, a3);
  if ( a5 >= 4 )
  {
    if ( a4 )
    {
      v26 = v9;
      v27 = a2;
      v18 = 0;
      v19 = 0;
      v20 = 0;
      v13 = 0;
      do
      {
        v21 = *(unsigned __int8 *)(a3 + v20);
        v18 = v21 | (v18 << 8);
        v22 = v19 + 2;
        v19 |= 8u;
        do
        {
          v23 = v13;
          v19 -= 6LL;
          ++v13;
          *(_BYTE *)(a1 + v23) = sub_10041264C((v18 >> v22) & 0x3F);
          v22 -= 6;
        }
        while ( v19 > 5 );
        ++v20;
      }
      while ( v20 != a4 );
      if ( v19 )
      {
        v17 = sub_10041264C((v21 << -v22) & 0x3F);
        goto LABEL_22;
      }
      goto LABEL_24;
    }
LABEL_23:
    v13 = 0;
    goto LABEL_25;
  }
  if ( !a4 )
    goto LABEL_23;
  v26 = v9;
  v27 = a2;
  v10 = 0;
  v11 = 0;
  v12 = 0;
  v13 = 0;
  do
  {
    v14 = *(unsigned __int8 *)(a3 + v12);
    v10 = v14 | (v10 << 8);
    v15 = v11 + 2;
    v11 |= 8u;
    do
    {
      v16 = v13;
      v11 -= 6LL;
      ++v13;
      *(_BYTE *)(a1 + v16) = sub_1004126D4((v10 >> v15) & 0x3F);
      v15 -= 6;
    }
    while ( v11 > 5 );
    ++v12;
  }
  while ( v12 != a4 );
  if ( v11 )
  {
    v17 = sub_1004126D4((v14 << -v15) & 0x3F);
LABEL_22:
    v9 = v26;
    v7 = v27;
    *(_BYTE *)(a1 + v13++) = v17;
    goto LABEL_25;
  }
LABEL_24:
  v9 = v26;
  v7 = v27;
LABEL_25:
  if ( v9 <= v13 )
    v9 = v13;
  else
    memset((void *)(a1 + v13), 61, v9 - v13);
  if ( v7 <= v9 + 1 )
    v24 = v9 + 1;
  else
    v24 = v7;
  bzero((void *)(a1 + v9), v24 - v9);
  return a1;
}
