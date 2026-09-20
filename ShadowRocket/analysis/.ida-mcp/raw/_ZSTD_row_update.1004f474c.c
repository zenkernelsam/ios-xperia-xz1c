// _ZSTD_row_update @ 0x1004f474c
__int64 __fastcall ZSTD_row_update(__int64 result, int a2)
{
  unsigned int v2; // w8
  int v3; // w9
  unsigned __int64 v4; // x10
  __int64 v5; // x12
  unsigned int v6; // w11
  unsigned int v7; // w13
  __int64 v8; // x14
  int v9; // w17
  char v10; // w15
  __int64 v11; // x16
  char v12; // w17
  unsigned __int64 v13; // x5
  unsigned __int64 v14; // x6
  unsigned __int64 v15; // x6
  __int64 v16; // x7
  _BYTE *v17; // x6
  __int64 v18; // x20
  __int64 v19; // x19

  v2 = *(_DWORD *)(result + 268);
  if ( v2 >= 6 )
    v2 = 6;
  if ( v2 <= 4 )
    LOBYTE(v2) = 4;
  if ( *(_DWORD *)(result + 272) >= 6u )
    v3 = 6;
  else
    v3 = *(_DWORD *)(result + 272);
  v4 = *(unsigned int *)(result + 44);
  v5 = *(_QWORD *)(result + 8);
  v6 = a2 - v5;
  if ( (unsigned int)v4 < a2 - (int)v5 )
  {
    v7 = ~(-1 << v2);
    v8 = *(_QWORD *)(result + 112);
    v9 = *(_DWORD *)(result + 52);
    v10 = 56 - v9;
    v11 = *(_QWORD *)(result + 56);
    v12 = 24 - v9;
    do
    {
      v13 = *(_QWORD *)(result + 96);
      if ( v3 == 5 )
      {
        v14 = 0xCF1BBCDCBB000000LL * *(_QWORD *)(v5 + v4);
      }
      else
      {
        if ( v3 != 6 )
        {
          LODWORD(v13) = ((-1640531535 * *(_DWORD *)(v5 + v4)) ^ (unsigned int)v13) >> v12;
          goto LABEL_16;
        }
        v14 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v5 + v4);
      }
      v13 = (v14 ^ v13) >> v10;
LABEL_16:
      v15 = (unsigned __int64)((unsigned int)v13 >> 8) << v2;
      v16 = v8 + 4 * v15;
      v17 = (_BYTE *)(v11 + v15);
      if ( (((unsigned __int8)*v17 + 127) & v7) != 0 )
        v18 = 0;
      else
        v18 = v7;
      v19 = v18 + (((unsigned __int8)*v17 + 127) & v7);
      *v17 = v19;
      v17[v19] = v13;
      *(_DWORD *)(v16 + 4 * v19) = v4++;
    }
    while ( v4 < v6 );
  }
  *(_DWORD *)(result + 44) = v6;
  return result;
}
