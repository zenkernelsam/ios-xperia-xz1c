// _aez_rijndaelEncryptRound @ 0x1002457c4
_DWORD *__fastcall aez_rijndaelEncryptRound(_DWORD *result, int a2, __int64 a3, int a4)
{
  unsigned int v4; // w11
  unsigned int v5; // w9
  unsigned int v6; // w10
  unsigned int v7; // w8
  int v8; // w14
  _DWORD *v9; // x12
  __int64 v10; // x13
  unsigned int v11; // w14
  unsigned int v12; // w6
  unsigned int v13; // w19
  unsigned int v14; // w22
  int v15; // w5
  unsigned int v16; // w6
  unsigned int v17; // w7
  int v18; // w5
  unsigned int v19; // w6
  _DWORD *v20; // x12
  unsigned int v21; // w15
  unsigned int v22; // w16
  unsigned int v23; // w17
  int v24; // w12
  int v25; // w14

  v4 = bswap32(*(_DWORD *)a3) ^ *result;
  v5 = bswap32(*(_DWORD *)(a3 + 4)) ^ result[1];
  v6 = bswap32(*(_DWORD *)(a3 + 8)) ^ result[2];
  v7 = bswap32(*(_DWORD *)(a3 + 12)) ^ result[3];
  if ( a4 >= a2 )
    v8 = a2 - 1;
  else
    v8 = a4;
  v9 = result + 4;
  if ( v8 >= 1 )
  {
    v10 = 4LL * (unsigned int)(v8 - 1);
    v11 = v8 + 1;
    do
    {
      v12 = (unsigned __int8)v4;
      v13 = BYTE1(v4);
      v14 = BYTE2(v4);
      v4 = dword_1005C9E28[BYTE2(v5)]
         ^ dword_1005C9A28[HIBYTE(v4)]
         ^ dword_1005CA228[BYTE1(v6)]
         ^ dword_1005CA628[(unsigned __int8)v7]
         ^ *v9;
      v15 = dword_1005C9E28[BYTE2(v6)] ^ dword_1005C9A28[HIBYTE(v5)] ^ dword_1005CA228[BYTE1(v7)] ^ dword_1005CA628[v12];
      v16 = (unsigned __int8)v5;
      v17 = BYTE1(v5);
      v5 = v15 ^ v9[1];
      v18 = dword_1005C9E28[BYTE2(v7)] ^ dword_1005C9A28[HIBYTE(v6)] ^ dword_1005CA228[v13] ^ dword_1005CA628[v16];
      v19 = (unsigned __int8)v6;
      v6 = v18 ^ v9[2];
      v7 = dword_1005C9E28[v14] ^ dword_1005C9A28[HIBYTE(v7)] ^ dword_1005CA228[v17] ^ dword_1005CA628[v19] ^ v9[3];
      v9 += 4;
      --v11;
    }
    while ( v11 > 1 );
    v20 = &result[v10];
    result = (_DWORD *)((char *)result + v10 * 4 + 16);
    v9 = v20 + 8;
  }
  if ( a4 == a2 )
  {
    v21 = (unsigned __int8)v4;
    v22 = BYTE1(v4);
    v23 = BYTE2(v4);
    v4 = ((byte_1005C9628[4 * HIBYTE(v4) + 3] << 24)
        | (byte_1005C9628[4 * BYTE2(v5) + 2] << 16)
        | (byte_1005C9628[4 * BYTE1(v6) + 1] << 8)
        | byte_1005C9628[4 * (unsigned __int8)v7])
       ^ *v9;
    v24 = ((byte_1005C9628[4 * HIBYTE(v5) + 3] << 24)
         | (byte_1005C9628[4 * BYTE2(v6) + 2] << 16)
         | (byte_1005C9628[4 * BYTE1(v7) + 1] << 8)
         | byte_1005C9628[4 * v21])
        ^ result[5];
    v25 = ((byte_1005C9628[4 * HIBYTE(v6) + 3] << 24)
         | (byte_1005C9628[4 * BYTE2(v7) + 2] << 16)
         | (byte_1005C9628[4 * v22 + 1] << 8)
         | byte_1005C9628[4 * (unsigned __int8)v5])
        ^ result[6];
    v7 = ((byte_1005C9628[4 * HIBYTE(v7) + 3] << 24)
        | (byte_1005C9628[4 * v23 + 2] << 16)
        | (byte_1005C9628[4 * BYTE1(v5) + 1] << 8)
        | byte_1005C9628[4 * (unsigned __int8)v6])
       ^ result[7];
    v5 = v24;
    v6 = v25;
  }
  *(_BYTE *)a3 = HIBYTE(v4);
  *(_BYTE *)(a3 + 1) = BYTE2(v4);
  *(_BYTE *)(a3 + 2) = BYTE1(v4);
  *(_BYTE *)(a3 + 3) = v4;
  *(_BYTE *)(a3 + 4) = HIBYTE(v5);
  *(_BYTE *)(a3 + 5) = BYTE2(v5);
  *(_BYTE *)(a3 + 6) = BYTE1(v5);
  *(_BYTE *)(a3 + 7) = v5;
  *(_BYTE *)(a3 + 8) = HIBYTE(v6);
  *(_BYTE *)(a3 + 9) = BYTE2(v6);
  *(_BYTE *)(a3 + 10) = BYTE1(v6);
  *(_BYTE *)(a3 + 11) = v6;
  *(_BYTE *)(a3 + 12) = HIBYTE(v7);
  *(_BYTE *)(a3 + 13) = BYTE2(v7);
  *(_BYTE *)(a3 + 14) = BYTE1(v7);
  *(_BYTE *)(a3 + 15) = v7;
  return result;
}
