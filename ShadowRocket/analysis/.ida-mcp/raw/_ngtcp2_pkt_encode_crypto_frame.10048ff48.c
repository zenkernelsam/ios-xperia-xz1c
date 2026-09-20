// _ngtcp2_pkt_encode_crypto_frame @ 0x10048ff48
__int64 __fastcall ngtcp2_pkt_encode_crypto_frame(_BYTE *a1, unsigned __int64 a2, _QWORD *a3)
{
  __int64 v6; // x21
  __int64 v7; // x8
  __int64 v8; // x23
  __int64 *v9; // x9
  __int64 v10; // t1
  unsigned __int64 v11; // x21
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x22
  unsigned __int64 v15; // x23
  __int64 v16; // x8
  __int64 v17; // x1

  v6 = ngtcp2_put_uvarintlen(a3[3]) + 1;
  v7 = a3[4];
  if ( v7 )
  {
    v8 = 0;
    v9 = (__int64 *)(a3[5] + 8LL);
    do
    {
      v10 = *v9;
      v9 += 2;
      v8 += v10;
      --v7;
    }
    while ( v7 );
  }
  else
  {
    v8 = 0;
  }
  v11 = v6 + v8 + ngtcp2_put_uvarintlen(v8);
  if ( v11 > a2 )
    return -202;
  *a1 = 6;
  v12 = ngtcp2_put_uvarint(a1 + 1, a3[3]);
  v13 = ngtcp2_put_uvarint(v12, v8);
  if ( a3[4] )
  {
    v14 = 0;
    v15 = 0;
    do
    {
      v16 = a3[5];
      v17 = *(_QWORD *)(v16 + v14);
      if ( !v17 )
        sub_10052B1B0(v13);
      v13 = ngtcp2_cpymem(v13, v17, *(_QWORD *)(v16 + v14 + 8));
      ++v15;
      v14 += 16;
    }
    while ( v15 < a3[4] );
  }
  if ( v13 - (_QWORD)a1 != v11 )
    sub_10052B1D8();
  return v11;
}
