// _ZSTD_fillDoubleHashTable @ 0x1004e6d4c
__int64 __fastcall ZSTD_fillDoubleHashTable(__int64 result, __int64 a2, int a3, int a4)
{
  __int64 v4; // x8
  int v5; // w9
  __int64 v6; // x10
  __int64 v7; // x11
  __int64 v8; // x14
  __int64 v9; // x13
  unsigned __int64 v10; // x12
  unsigned __int64 v11; // x15
  int v12; // w4
  int v13; // w5
  char v14; // w4
  char v15; // w5
  int v16; // w14
  unsigned __int64 v17; // x6
  int v18; // w19
  __int64 v19; // x20
  unsigned __int64 v20; // x21
  unsigned __int64 v21; // x21
  unsigned __int64 v22; // x20
  unsigned __int64 v23; // x22
  bool v24; // cf
  unsigned __int64 v25; // x6
  int v26; // w4
  int v27; // w5
  char v28; // w4
  char v29; // w5
  unsigned __int64 v30; // x6
  int v31; // w19
  __int64 v32; // x20
  unsigned __int64 v33; // x21
  unsigned __int64 v34; // x21
  unsigned __int64 v35; // x20
  unsigned __int64 v36; // x6

  v4 = *(_QWORD *)(result + 112);
  v5 = *(_DWORD *)(result + 272);
  v6 = *(_QWORD *)(result + 128);
  v7 = *(_QWORD *)(result + 8);
  v8 = *(unsigned int *)(result + 44);
  v9 = v7 + v8;
  v10 = a2 - 8;
  v11 = v7 + v8 + 2;
  if ( a4 != 1 )
  {
    if ( v11 > v10 )
      return result;
    v26 = *(_DWORD *)(result + 260);
    v27 = *(_DWORD *)(result + 264);
    result = (unsigned int)(64 - v26);
    v28 = 32 - v26;
    v29 = 64 - v27;
    while ( 1 )
    {
      v30 = 0;
      v31 = v8;
      do
      {
        if ( v5 > 6 )
        {
          if ( v5 == 7 )
          {
            v32 = *(_QWORD *)(v9 + v30);
            v33 = 0xCF1BBCDCBFA56300LL * v32;
          }
          else
          {
            if ( v5 != 8 )
            {
LABEL_36:
              v34 = (unsigned int)(-1640531535 * *(_DWORD *)(v9 + v30)) >> v28;
              v32 = *(_QWORD *)(v9 + v30);
              goto LABEL_40;
            }
            v32 = *(_QWORD *)(v9 + v30);
            v33 = 0xCF1BBCDCB7A56463LL * v32;
          }
        }
        else if ( v5 == 5 )
        {
          v32 = *(_QWORD *)(v9 + v30);
          v33 = 0xCF1BBCDCBB000000LL * v32;
        }
        else
        {
          if ( v5 != 6 )
            goto LABEL_36;
          v32 = *(_QWORD *)(v9 + v30);
          v33 = 0xCF1BBCDCBF9B0000LL * v32;
        }
        v34 = v33 >> result;
LABEL_40:
        v35 = (0xCF1BBCDCB7A56463LL * v32) >> v29;
        if ( v30 )
        {
          if ( *(_DWORD *)(v4 + 4 * v35) )
          {
            if ( !a3 )
              break;
            goto LABEL_46;
          }
        }
        else
        {
          *(_DWORD *)(v6 + 4 * v34) = v9 - v7;
        }
        *(_DWORD *)(v4 + 4 * v35) = v31;
        if ( !a3 )
          break;
LABEL_46:
        ++v31;
        v24 = v30++ >= 2;
      }
      while ( !v24 );
      v36 = v9 + 5;
      v9 += 3;
      LODWORD(v8) = v8 + 3;
      if ( v36 > v10 )
        return result;
    }
  }
  if ( v11 > v10 )
    return result;
  v12 = *(_DWORD *)(result + 260);
  v13 = *(_DWORD *)(result + 264);
  result = (unsigned int)(56 - v12);
  v14 = 24 - v12;
  v15 = 56 - v13;
  v16 = (_DWORD)v8 << 8;
  do
  {
    v17 = 0;
    v18 = v16;
    do
    {
      if ( v5 > 6 )
      {
        if ( v5 == 7 )
        {
          v19 = *(_QWORD *)(v9 + v17);
          v20 = 0xCF1BBCDCBFA56300LL * v19;
        }
        else
        {
          if ( v5 != 8 )
          {
LABEL_12:
            v21 = (unsigned int)(-1640531535 * *(_DWORD *)(v9 + v17)) >> v14;
            v19 = *(_QWORD *)(v9 + v17);
            goto LABEL_16;
          }
          v19 = *(_QWORD *)(v9 + v17);
          v20 = 0xCF1BBCDCB7A56463LL * v19;
        }
      }
      else if ( v5 == 5 )
      {
        v19 = *(_QWORD *)(v9 + v17);
        v20 = 0xCF1BBCDCBB000000LL * v19;
      }
      else
      {
        if ( v5 != 6 )
          goto LABEL_12;
        v19 = *(_QWORD *)(v9 + v17);
        v20 = 0xCF1BBCDCBF9B0000LL * v19;
      }
      v21 = v20 >> result;
LABEL_16:
      v22 = (0xCF1BBCDCB7A56463LL * v19) >> v15;
      v23 = v22 >> 8;
      if ( v17 )
      {
        if ( *(_DWORD *)(v4 + 4 * v23) )
        {
          if ( !a3 )
            break;
          goto LABEL_22;
        }
      }
      else
      {
        *(_DWORD *)(v6 + ((v21 >> 6) & 0x3FFFFFFFFFFFFFCLL)) = (unsigned __int8)v21 | (((_DWORD)v9 - (_DWORD)v7) << 8);
      }
      *(_DWORD *)(v4 + 4 * v23) = v18 + (unsigned __int8)v22;
      if ( !a3 )
        break;
LABEL_22:
      v18 += 256;
      v24 = v17++ >= 2;
    }
    while ( !v24 );
    v25 = v9 + 5;
    v9 += 3;
    v16 += 768;
  }
  while ( v25 <= v10 );
  return result;
}
