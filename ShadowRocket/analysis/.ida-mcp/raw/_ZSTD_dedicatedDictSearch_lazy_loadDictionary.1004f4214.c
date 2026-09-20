// _ZSTD_dedicatedDictSearch_lazy_loadDictionary @ 0x1004f4214
__int64 __fastcall ZSTD_dedicatedDictSearch_lazy_loadDictionary(__int64 result, int a2)
{
  __int64 v2; // x9
  unsigned int v3; // w8
  unsigned int v4; // w10
  unsigned __int64 v5; // x7
  unsigned int v6; // w17
  unsigned int v7; // w1
  unsigned int v8; // w19
  int v9; // w16
  char v10; // w2
  unsigned int v11; // w10
  unsigned int v12; // w10
  unsigned __int64 v13; // x3
  __int64 v14; // x15
  __int64 v15; // x4
  __int64 v16; // x5
  int v17; // w24
  unsigned __int64 v18; // x24
  unsigned __int64 v19; // x24
  __int64 v20; // x7
  __int64 v21; // x21
  __int64 v22; // x6
  unsigned int v23; // w23
  int v24; // w23
  __int64 v25; // x22
  int v26; // w22
  unsigned int v27; // w24
  unsigned int v28; // w25
  bool v29; // cf
  int v30; // w26
  int v31; // w25
  int v32; // w24
  unsigned int v33; // w23
  unsigned int v34; // w17
  int *v35; // x1
  unsigned int v36; // w2
  __int64 v37; // x3
  int v38; // t1
  unsigned __int64 v39; // x17
  char v40; // w1
  char v41; // w16
  int v42; // w5
  unsigned __int64 v43; // x5
  unsigned __int64 v44; // x5

  v2 = *(_QWORD *)(result + 8);
  v3 = a2 - v2;
  v4 = 1 << *(_DWORD *)(result + 260);
  v5 = *(unsigned int *)(result + 44);
  if ( v4 >= a2 - (int)v2 - (int)v5 )
    v6 = *(_DWORD *)(result + 44);
  else
    v6 = a2 - v2 - v4;
  v7 = (1 << *(_DWORD *)(result + 268)) - 3;
  if ( v7 >= 0xFF )
    v8 = 255;
  else
    v8 = (1 << *(_DWORD *)(result + 268)) - 3;
  v9 = *(_DWORD *)(result + 264);
  v10 = v9 - 2;
  v11 = 3 << (v9 - 2);
  v29 = v3 >= v11;
  v12 = v3 - v11;
  if ( v12 != 0 && v29 )
    v13 = v12;
  else
    v13 = (unsigned int)v5;
  v14 = *(_QWORD *)(result + 112);
  v15 = *(_QWORD *)(result + 128);
  v16 = v14 + 4 * (1LL << v10);
  if ( v3 > (unsigned int)v5 )
  {
    do
    {
      v17 = *(_DWORD *)(result + 272);
      if ( v17 > 6 )
      {
        if ( v17 == 7 )
        {
          v18 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)(v2 + v5);
          goto LABEL_21;
        }
        if ( v17 == 8 )
        {
          v18 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)(v2 + v5);
          goto LABEL_21;
        }
      }
      else
      {
        if ( v17 == 5 )
        {
          v18 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v2 + v5);
          goto LABEL_21;
        }
        if ( v17 == 6 )
        {
          v18 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v2 + v5);
LABEL_21:
          v19 = v18 >> (66 - (unsigned __int8)v9);
          goto LABEL_22;
        }
      }
      LODWORD(v19) = (unsigned int)(-1640531535 * *(_DWORD *)(v2 + v5)) >> (34 - v9);
LABEL_22:
      if ( v5 >= v13 )
        *(_DWORD *)(v16 + 4LL * (unsigned int)(v5 - v13)) = *(_DWORD *)(v14 + 4LL * (unsigned int)v19);
      *(_DWORD *)(v14 + 4LL * (unsigned int)v19) = v5++;
    }
    while ( v5 < v3 );
  }
  v20 = 0;
  v21 = 0;
  v22 = (unsigned int)(1 << v10);
  if ( v8 <= 1 )
    v8 = 1;
  do
  {
    v23 = *(_DWORD *)(v14 + 4 * v20);
    if ( v23 < (unsigned int)v13 )
      goto LABEL_28;
    v26 = 0;
    v27 = 0;
    do
    {
      if ( v23 < v6 )
        ++v26;
      v28 = v27 + 1;
      v23 = *(_DWORD *)(v16 + 4LL * (v23 - (unsigned int)v13));
      v29 = v23 < (unsigned int)v13 || v27++ >= 2;
    }
    while ( !v29 );
    if ( v28 != 3 || !v7 )
      goto LABEL_28;
    v30 = 0;
    v31 = 255 * v8;
    while ( 1 )
    {
      v32 = v30;
      if ( v23 < v6 )
      {
        if ( !v23 )
          break;
        if ( (unsigned int)++v26 > 3 )
          break;
      }
      *(_DWORD *)(v15 + 4LL * (unsigned int)(v21 + v30)) = v23;
      v29 = v23 >= (unsigned int)v13;
      v33 = v23 - v13;
      if ( !v29 )
      {
        v25 = (unsigned int)(v21 + v30 + 1);
        v24 = v30 + ((_DWORD)v21 << 8) + 1;
        goto LABEL_29;
      }
      ++v30;
      v23 = *(_DWORD *)(v16 + 4LL * v33);
      v31 -= 256;
      if ( v8 == v30 )
      {
        v24 = ((_DWORD)v21 << 8) - v31;
        v25 = (unsigned int)(v21 + v32 + 1);
        goto LABEL_29;
      }
    }
    v25 = (unsigned int)(v21 + v30);
    if ( !v30 )
    {
      v21 = (unsigned int)v21;
LABEL_28:
      v24 = 0;
      v25 = v21;
      goto LABEL_29;
    }
    v24 = v30 + ((_DWORD)v21 << 8);
LABEL_29:
    *(_DWORD *)(v14 + 4 * v20++) = v24;
    v21 = v25;
  }
  while ( v20 != v22 );
  v34 = (4 << v10) - 4;
  v35 = (int *)(v14 + 4LL * (unsigned int)(v22 - 1));
  v36 = 4 * v22 - 1;
  do
  {
    v37 = v14 + 4LL * v34;
    v38 = *v35--;
    *(_DWORD *)(v37 + 8) = 0;
    *(_QWORD *)v37 = 0;
    *(_DWORD *)(v14 + 4LL * v36) = v38;
    v34 -= 4;
    v36 -= 4;
    LODWORD(v22) = v22 - 1;
  }
  while ( (_DWORD)v22 );
  v39 = *(unsigned int *)(result + 44);
  if ( (unsigned int)v39 < v3 )
  {
    v40 = 66 - v9;
    v41 = 34 - v9;
    do
    {
      v42 = *(_DWORD *)(result + 272);
      if ( v42 > 6 )
      {
        if ( v42 == 7 )
        {
          v43 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)(v2 + v39);
          goto LABEL_65;
        }
        if ( v42 == 8 )
        {
          v43 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)(v2 + v39);
          goto LABEL_65;
        }
      }
      else
      {
        if ( v42 == 5 )
        {
          v43 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v2 + v39);
          goto LABEL_65;
        }
        if ( v42 == 6 )
        {
          v43 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v2 + v39);
LABEL_65:
          v44 = v43 >> v40;
          goto LABEL_66;
        }
      }
      LODWORD(v44) = (unsigned int)(-1640531535 * *(_DWORD *)(v2 + v39)) >> v41;
LABEL_66:
      *(_QWORD *)(v14 - 4 + ((16 * (v44 & 0x3FFFFFFF)) | 8)) = *(_QWORD *)(v14 - 8 + ((16 * (v44 & 0x3FFFFFFF)) | 8));
      *(_DWORD *)(v14 + 16 * (v44 & 0x3FFFFFFF)) = v39++;
    }
    while ( v39 < v3 );
  }
  *(_DWORD *)(result + 44) = v3;
  return result;
}
