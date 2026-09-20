// _ZSTD_fillHashTable @ 0x1004edce8
__int64 __fastcall ZSTD_fillHashTable(__int64 result, __int64 a2, int a3, int a4)
{
  __int64 v4; // x8
  int v5; // w9
  __int64 v6; // x10
  __int64 v7; // x4
  _QWORD *v8; // x11
  unsigned __int64 v9; // x12
  unsigned __int64 v10; // x13
  int v11; // w3
  char v12; // w3
  int v13; // w4
  unsigned __int64 v14; // x5
  unsigned __int64 v15; // x5
  int v16; // w5
  __int64 k; // x6
  unsigned __int64 v18; // x7
  unsigned __int64 v19; // x7
  int v20; // w3
  char v21; // w3
  int i; // w4
  unsigned __int64 v23; // x5
  unsigned __int64 v24; // x5
  int v25; // w5
  __int64 j; // x6
  unsigned __int64 v27; // x7
  unsigned __int64 v28; // x7

  v4 = *(_QWORD *)(result + 112);
  v5 = *(_DWORD *)(result + 272);
  v6 = *(_QWORD *)(result + 8);
  v7 = *(unsigned int *)(result + 44);
  v8 = (_QWORD *)(v6 + v7);
  v9 = a2 - 6;
  v10 = v6 + v7 + 3;
  if ( a4 != 1 )
  {
    if ( v10 >= v9 )
      return result;
    v20 = *(_DWORD *)(result + 264);
    result = (unsigned int)(64 - v20);
    v21 = 32 - v20;
    for ( i = v7 + 1; ; i += 3 )
    {
      if ( v5 > 6 )
      {
        if ( v5 == 7 )
        {
          v23 = 0xCF1BBCDCBFA56300LL * *v8;
        }
        else
        {
          if ( v5 != 8 )
          {
LABEL_42:
            v24 = (unsigned int)(-1640531535 * *(_DWORD *)v8) >> v21;
            goto LABEL_46;
          }
          v23 = 0xCF1BBCDCB7A56463LL * *v8;
        }
      }
      else if ( v5 == 5 )
      {
        v23 = 0xCF1BBCDCBB000000LL * *v8;
      }
      else
      {
        if ( v5 != 6 )
          goto LABEL_42;
        v23 = 0xCF1BBCDCBF9B0000LL * *v8;
      }
      v24 = v23 >> result;
LABEL_46:
      *(_DWORD *)(v4 + 4 * v24) = (_DWORD)v8 - v6;
      if ( a3 )
      {
        v25 = i;
        for ( j = 1; j != 3; ++j )
        {
          if ( v5 > 6 )
          {
            if ( v5 == 7 )
            {
              v27 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)((char *)v8 + j);
              goto LABEL_58;
            }
            if ( v5 == 8 )
            {
              v27 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)((char *)v8 + j);
              goto LABEL_58;
            }
          }
          else
          {
            if ( v5 == 5 )
            {
              v27 = 0xCF1BBCDCBB000000LL * *(_QWORD *)((char *)v8 + j);
              goto LABEL_58;
            }
            if ( v5 == 6 )
            {
              v27 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)((char *)v8 + j);
LABEL_58:
              v28 = v27 >> result;
              goto LABEL_59;
            }
          }
          v28 = (unsigned int)(-1640531535 * *(_DWORD *)((char *)v8 + j)) >> v21;
LABEL_59:
          if ( !*(_DWORD *)(v4 + 4 * v28) )
            *(_DWORD *)(v4 + 4 * v28) = v25;
          ++v25;
        }
      }
      v10 += 3LL;
      v8 = (_QWORD *)((char *)v8 + 3);
      if ( v10 >= v9 )
        return result;
    }
  }
  if ( v10 < v9 )
  {
    v11 = *(_DWORD *)(result + 264);
    result = (unsigned int)(56 - v11);
    v12 = 24 - v11;
    v13 = ((_DWORD)v7 << 8) + 256;
    do
    {
      if ( v5 > 6 )
      {
        if ( v5 == 7 )
        {
          v14 = 0xCF1BBCDCBFA56300LL * *v8;
        }
        else
        {
          if ( v5 != 8 )
          {
LABEL_11:
            v15 = (unsigned int)(-1640531535 * *(_DWORD *)v8) >> v12;
            goto LABEL_15;
          }
          v14 = 0xCF1BBCDCB7A56463LL * *v8;
        }
      }
      else if ( v5 == 5 )
      {
        v14 = 0xCF1BBCDCBB000000LL * *v8;
      }
      else
      {
        if ( v5 != 6 )
          goto LABEL_11;
        v14 = 0xCF1BBCDCBF9B0000LL * *v8;
      }
      v15 = v14 >> result;
LABEL_15:
      *(_DWORD *)(v4 + ((v15 >> 6) & 0x3FFFFFFFFFFFFFCLL)) = (unsigned __int8)v15 | (((_DWORD)v8 - (_DWORD)v6) << 8);
      if ( a3 )
      {
        v16 = v13;
        for ( k = 1; k != 3; ++k )
        {
          if ( v5 > 6 )
          {
            if ( v5 == 7 )
            {
              v18 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)((char *)v8 + k);
              goto LABEL_27;
            }
            if ( v5 == 8 )
            {
              v18 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)((char *)v8 + k);
              goto LABEL_27;
            }
          }
          else
          {
            if ( v5 == 5 )
            {
              v18 = 0xCF1BBCDCBB000000LL * *(_QWORD *)((char *)v8 + k);
              goto LABEL_27;
            }
            if ( v5 == 6 )
            {
              v18 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)((char *)v8 + k);
LABEL_27:
              v19 = v18 >> result;
              goto LABEL_28;
            }
          }
          v19 = (unsigned int)(-1640531535 * *(_DWORD *)((char *)v8 + k)) >> v12;
LABEL_28:
          if ( !*(_DWORD *)(v4 + 4 * (v19 >> 8)) )
            *(_DWORD *)(v4 + 4 * (v19 >> 8)) = v16 + (unsigned __int8)v19;
          v16 += 256;
        }
      }
      v10 += 3LL;
      v13 += 768;
      v8 = (_QWORD *)((char *)v8 + 3);
    }
    while ( v10 < v9 );
  }
  return result;
}
