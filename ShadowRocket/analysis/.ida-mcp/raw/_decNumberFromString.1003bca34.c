// _decNumberFromString @ 0x1003bca34
__int64 __fastcall decNumberFromString(__int64 a1, unsigned __int8 *a2, __int64 a3)
{
  __int64 v5; // x8
  int v6; // w21
  unsigned __int8 *v7; // x9
  unsigned __int8 *v8; // x25
  char v9; // w23
  unsigned __int8 *j; // x24
  unsigned __int8 *v11; // x10
  int v12; // w11
  __int64 v14; // x8
  int v15; // w8
  unsigned __int8 *v16; // x10
  bool v17; // zf
  __int64 v18; // x12
  int v19; // w12
  _BYTE *v20; // x13
  int v21; // w10
  _BYTE *v22; // x11
  int v23; // w13
  unsigned __int64 v24; // x14
  int v25; // w12
  __int64 v26; // x8
  int v27; // w12
  int v28; // w26
  __int64 v29; // x16
  int v31; // w10
  signed __int64 v32; // x8
  int v33; // w10
  int v35; // w28
  int v36; // w27
  unsigned int v37; // w8
  char *v38; // x22
  char *v39; // x2
  unsigned int v40; // w9
  __int64 i; // x8
  int v42; // w12
  __int16 v43; // w10
  int v44; // w8
  unsigned __int64 v45; // x11
  char *v46; // x9
  int v47; // w12
  int v48; // w13
  bool v49; // vf
  int v51; // w8
  int v52; // t1
  int v53; // w8
  unsigned int v54; // [xsp+0h] [xbp-80h] BYREF
  int v55; // [xsp+4h] [xbp-7Ch] BYREF
  char v56; // [xsp+Ah] [xbp-76h] BYREF

  v5 = 0;
  v6 = 0;
  v7 = 0;
  v8 = 0;
  v9 = 0;
  v54 = 0;
  j = a2;
  while ( 1 )
  {
    v11 = &a2[v5];
    v12 = a2[v5];
    if ( (unsigned int)(v12 - 48) <= 9 )
    {
      ++v6;
      goto LABEL_17;
    }
    if ( v12 != 46 || v7 != 0 )
      break;
    if ( v11 == j )
      ++j;
    v7 = &a2[v5];
LABEL_16:
    v11 = v8;
LABEL_17:
    ++v5;
    v8 = v11;
  }
  if ( !v5 )
  {
    if ( v12 == 43 )
    {
      ++j;
    }
    else
    {
      if ( v12 != 45 )
        goto LABEL_19;
      ++j;
      v9 = 0x80;
    }
    goto LABEL_16;
  }
  a2 += v5;
LABEL_19:
  if ( v8 )
  {
    if ( v12 )
    {
      v14 = 1;
      v54 = 1;
      if ( (v12 | 0x20) != 0x65 )
        goto LABEL_104;
      v16 = a2 + 1;
      v15 = a2[1];
      v17 = v15 == 45 || v15 == 43;
      v18 = 1;
      if ( v17 )
      {
        v18 = 2;
        v16 = a2 + 2;
      }
      v19 = a2[v18];
      if ( !v19 )
        goto LABEL_103;
      v20 = v16 + 1;
      do
      {
        LOBYTE(v21) = v19;
        v22 = v20;
        if ( v19 != 48 )
          break;
        ++v20;
        v19 = (unsigned __int8)*v22;
      }
      while ( *v22 );
      v23 = (unsigned __int8)*(v22 - 1);
      if ( (unsigned int)(v23 - 58) >= 0xFFFFFFF6 )
      {
        v25 = 0;
        v29 = 0;
        do
        {
          v25 = v23 + 10 * v25 - 48;
          v24 = v29 + 1;
          v23 = (unsigned __int8)v22[v29++];
        }
        while ( (unsigned int)(v23 - 58) > 0xFFFFFFF5 );
      }
      else
      {
        v24 = 0;
        v25 = 0;
      }
      if ( v23 )
        goto LABEL_103;
      v21 = (char)v21;
      if ( v24 == 10 && v21 <= 49 )
        v31 = v25;
      else
        v31 = 1999999998;
      if ( v24 < 0xA )
        v31 = v25;
      if ( v15 == 45 )
        v28 = -v31;
      else
        v28 = v31;
      goto LABEL_55;
    }
    v28 = 0;
  }
  else
  {
    v14 = 1;
    v54 = 1;
    if ( !v12 || v7 )
      goto LABEL_104;
    v26 = 0;
    *(_BYTE *)(a1 + 8) = 0;
    *(_QWORD *)a1 = 1;
    *(_WORD *)(a1 + 10) = 0;
    while ( 1 )
    {
      v27 = a2[v26];
      if ( v27 != (unsigned __int8)aInfinity[v26] && v27 != (unsigned __int8)aInfinity_0[v26] )
        break;
      if ( !a2[v26] )
      {
LABEL_84:
        *(_BYTE *)(a1 + 8) = v9 | 0x40;
        return a1;
      }
      ++v26;
    }
    for ( i = 0; ; ++i )
    {
      v42 = a2[i];
      if ( v42 != (unsigned __int8)aInf[i] && v42 != (unsigned __int8)aInf_0[i] )
        break;
      if ( !a2[i] )
        goto LABEL_84;
    }
    *(_BYTE *)(a1 + 8) = v9 | 0x20;
    v51 = *a2;
    if ( (v51 | 0x20) == 0x73 )
    {
      v9 |= 0x10u;
      *(_BYTE *)(a1 + 8) = v9;
      v52 = *++a2;
      v51 = v52;
    }
    else
    {
      v9 |= 0x20u;
    }
    if ( (v51 | 0x20) != 0x6E || (a2[1] | 0x20) != 0x61 || (a2[2] | 0x20) != 0x6E )
      goto LABEL_103;
    for ( j = a2 + 3; ; ++j )
    {
      v53 = *j;
      if ( v53 != 48 )
        break;
    }
    if ( !*j )
      return a1;
    if ( (unsigned int)(v53 - 58) >= 0xFFFFFFF6 )
    {
      v8 = j - 1;
      do
      {
        ++v6;
        v53 = v8[2];
        ++v8;
      }
      while ( (unsigned int)(v53 - 58) > 0xFFFFFFF5 );
    }
    else
    {
      v8 = 0;
    }
    if ( v53 || v6 >= *(_DWORD *)a3 && (*(_BYTE *)(a3 + 24) || v6 > *(_DWORD *)a3) )
      goto LABEL_103;
    v28 = 0;
LABEL_55:
    v54 = 0;
  }
  if ( *j == 48 && j < v8 )
  {
    v32 = v8 - j;
    do
    {
      v33 = *j;
      if ( v33 != 46 )
      {
        if ( v33 != 48 )
          goto LABEL_64;
        --v6;
      }
      ++j;
      --v32;
    }
    while ( v32 );
    j = v8;
  }
LABEL_64:
  if ( v7 >= v8 || v7 == 0 )
    v35 = 0;
  else
    v35 = (_DWORD)v7 - (_DWORD)v8;
  v36 = *(_DWORD *)a3;
  if ( v6 <= *(_DWORD *)a3 )
  {
    v38 = 0;
    v39 = (char *)(a1 + 10);
    goto LABEL_77;
  }
  if ( v6 >= 50 )
  {
    v37 = (v6 + 2) / 3u;
    goto LABEL_76;
  }
  if ( (unsigned __int64)(v6 - 46LL) > 3 )
  {
    v38 = 0;
    v39 = &v56;
  }
  else
  {
    v37 = d2utable[v6];
LABEL_76:
    v39 = (char *)malloc(2 * v37);
    v38 = v39;
    if ( !v39 )
    {
      v14 = 16;
      goto LABEL_104;
    }
LABEL_77:
    if ( v6 > 49 )
    {
      v40 = (v6 + 2) / 3u;
      goto LABEL_88;
    }
  }
  v40 = d2utable[v6];
LABEL_88:
  v43 = 0;
  v44 = v35 + v28;
  v45 = 2LL * v40 - 2;
  v46 = &v39[v45];
  v47 = -3 * (v45 >> 1) + v6;
  while ( 2 )
  {
    v48 = (char)*j;
    if ( v48 == 46 )
    {
LABEL_94:
      ++j;
      continue;
    }
    break;
  }
  v43 = v48 + 10 * v43 - 48;
  if ( j != v8 )
  {
    v49 = __OFSUB__(v47--, 1);
    if ( (v47 < 0) ^ v49 | (v47 == 0) )
    {
      *(_WORD *)v46 = v43;
      v46 -= 2;
      v47 = 3;
      v43 = 0;
    }
    goto LABEL_94;
  }
  *(_WORD *)v46 = v43;
  *(_BYTE *)(a1 + 8) = v9;
  *(_DWORD *)a1 = v6;
  *(_DWORD *)(a1 + 4) = v44;
  if ( v6 > v36 )
  {
    v55 = 0;
    sub_1003BCF7C(a1, a3);
    goto LABEL_100;
  }
  if ( v44 <= *(_DWORD *)(a3 + 8) - v6 || v44 - 1 > *(_DWORD *)(a3 + 4) - v36 )
  {
    v55 = 0;
LABEL_100:
    sub_1003BD238(a1, a3, &v55, &v54);
  }
  if ( v38 )
    free(v38);
LABEL_103:
  v14 = v54;
  if ( v54 )
LABEL_104:
    sub_1003BD3A0(a1, v14, a3);
  return a1;
}
