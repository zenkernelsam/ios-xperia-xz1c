// _ZSTD_seqToCodes @ 0x1004d9858
__int64 __fastcall ZSTD_seqToCodes(__int64 a1)
{
  __int64 v1; // x8
  __int64 v2; // x9
  unsigned __int64 v3; // x10
  __int64 v4; // x10
  unsigned __int16 *v5; // x11
  _BYTE *v6; // x12
  _BYTE *v7; // x17
  _BYTE *v8; // x1
  unsigned int v9; // w3
  unsigned int v10; // w3
  char v11; // w5
  unsigned int v12; // w4
  unsigned int v13; // w3
  int v14; // w10

  v2 = *(_QWORD *)(a1 + 32);
  v1 = *(_QWORD *)(a1 + 40);
  v3 = *(_QWORD *)(a1 + 8) - *(_QWORD *)a1;
  if ( (v3 & 0x7FFFFFFF8LL) != 0 )
  {
    v4 = (unsigned int)(v3 >> 3);
    v5 = (unsigned __int16 *)(*(_QWORD *)a1 + 6LL);
    v6 = *(_BYTE **)(a1 + 48);
    v7 = *(_BYTE **)(a1 + 40);
    v8 = *(_BYTE **)(a1 + 32);
    do
    {
      v9 = *(v5 - 1);
      if ( v9 < 0x40 )
        LOBYTE(v10) = byte_100673ED0[*(v5 - 1)];
      else
        v10 = 50 - __clz(v9);
      v11 = __clz(*(_DWORD *)(v5 - 3));
      v12 = *v5;
      *v8 = v10;
      *v6 = 31 - v11;
      if ( v12 < 0x80 )
        LOBYTE(v13) = byte_100673F10[v12];
      else
        v13 = 67 - __clz(v12);
      v5 += 4;
      *v7++ = v13;
      ++v8;
      ++v6;
      --v4;
    }
    while ( v4 );
  }
  v14 = *(_DWORD *)(a1 + 72);
  if ( v14 == 1 )
  {
    *(_BYTE *)(v2 + *(unsigned int *)(a1 + 76)) = 35;
    v14 = *(_DWORD *)(a1 + 72);
  }
  if ( v14 == 2 )
    *(_BYTE *)(v1 + *(unsigned int *)(a1 + 76)) = 52;
  return 0;
}
