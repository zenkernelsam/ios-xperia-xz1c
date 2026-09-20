// _ZSTD_insertAndFindFirstIndex @ 0x1004f4598
__int64 __fastcall ZSTD_insertAndFindFirstIndex(__int64 a1, __int64 *a2)
{
  int v2; // w10
  __int64 v3; // x8
  int v4; // w9
  __int64 v5; // x12
  unsigned int v6; // w11
  unsigned __int64 v7; // x13
  int v8; // w14
  __int64 v9; // x16
  unsigned __int64 v10; // x19
  unsigned __int64 v11; // x19
  __int64 v12; // x10
  unsigned int v13; // w11
  unsigned __int64 v14; // x9

  v2 = *(_DWORD *)(a1 + 272);
  v3 = *(_QWORD *)(a1 + 112);
  v4 = *(_DWORD *)(a1 + 264);
  v5 = *(_QWORD *)(a1 + 8);
  v6 = (_DWORD)a2 - v5;
  v7 = *(unsigned int *)(a1 + 44);
  if ( (unsigned int)v7 < (int)a2 - (int)v5 )
  {
    v8 = ~(-1 << *(_DWORD *)(a1 + 260));
    v9 = *(_QWORD *)(a1 + 128);
    do
    {
      if ( v2 > 6 )
      {
        if ( v2 == 7 )
        {
          v10 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)(v5 + v7);
          goto LABEL_13;
        }
        if ( v2 == 8 )
        {
          v10 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 + v7);
          goto LABEL_13;
        }
      }
      else
      {
        if ( v2 == 5 )
        {
          v10 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v5 + v7);
          goto LABEL_13;
        }
        if ( v2 == 6 )
        {
          v10 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v5 + v7);
LABEL_13:
          v11 = v10 >> (64 - (unsigned __int8)v4);
          goto LABEL_14;
        }
      }
      v11 = (unsigned int)(-1640531535 * *(_DWORD *)(v5 + v7)) >> (32 - v4);
LABEL_14:
      *(_DWORD *)(v9 + 4LL * ((unsigned int)v7 & v8)) = *(_DWORD *)(v3 + 4 * v11);
      *(_DWORD *)(v3 + 4 * v11) = v7++;
    }
    while ( v7 < v6 );
  }
  *(_DWORD *)(a1 + 44) = v6;
  if ( v2 > 6 )
  {
    if ( v2 == 7 )
    {
      v12 = *a2;
      v13 = -1079680256;
      goto LABEL_25;
    }
    if ( v2 == 8 )
    {
      v12 = *a2;
      v13 = -1213897629;
      goto LABEL_25;
    }
  }
  else
  {
    if ( v2 == 5 )
    {
      v12 = *a2;
      v13 = -1157627904;
      goto LABEL_25;
    }
    if ( v2 == 6 )
    {
      v12 = *a2;
      v13 = -1080360960;
LABEL_25:
      v14 = (v12 * (v13 | 0xCF1BBCDC00000000LL)) >> -(char)v4;
      return *(unsigned int *)(v3 + 4 * v14);
    }
  }
  v14 = (unsigned int)(-1640531535 * *(_DWORD *)a2) >> -(char)v4;
  return *(unsigned int *)(v3 + 4 * v14);
}
