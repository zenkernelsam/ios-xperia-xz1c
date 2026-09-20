// _nghttp2_hd_huff_decode @ 0x100457020
__int64 __fastcall nghttp2_hd_huff_decode(unsigned __int16 *a1, __int64 a2, unsigned __int8 *a3, __int64 a4, int a5)
{
  __int64 v5; // x10
  __int64 v6; // x9
  char v7; // w11
  unsigned int v8; // t1
  unsigned __int16 *v9; // x12
  __int64 v10; // x10
  char v11; // w12
  _BYTE *v12; // x13
  unsigned __int16 *v13; // x12
  char v14; // w11
  char v15; // w12
  _BYTE *v16; // x13

  v5 = *a1;
  if ( a4 )
  {
    v6 = a4;
    do
    {
      v8 = *a3++;
      v7 = v8;
      v9 = (unsigned __int16 *)((char *)&huff_decode_table + 64 * v5 + (((unsigned __int64)v8 >> 2) & 0x3C));
      v10 = *v9;
      if ( (v9[1] & 2) != 0 )
      {
        v11 = *((_BYTE *)v9 + 3);
        v12 = *(_BYTE **)(a2 + 24);
        *(_QWORD *)(a2 + 24) = v12 + 1;
        *v12 = v11;
      }
      v13 = (unsigned __int16 *)((char *)&huff_decode_table + 64 * v10 + 4 * (v7 & 0xF));
      v5 = *v13;
      v14 = *((_BYTE *)v13 + 2);
      if ( (v14 & 2) != 0 )
      {
        v15 = *((_BYTE *)v13 + 3);
        v16 = *(_BYTE **)(a2 + 24);
        *(_QWORD *)(a2 + 24) = v16 + 1;
        *v16 = v15;
      }
      --v6;
    }
    while ( v6 );
  }
  else
  {
    v14 = *((_BYTE *)a1 + 2);
  }
  *a1 = v5;
  *((_BYTE *)a1 + 2) = v14;
  if ( (v14 & 1) != 0 || a5 == 0 )
    return a4;
  else
    return -523;
}
