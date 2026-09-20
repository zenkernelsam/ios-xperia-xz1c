// _ngtcp2_pkt_decode_crypto_frame @ 0x10048f030
__int64 __fastcall ngtcp2_pkt_decode_crypto_frame(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  __int64 v6; // x22
  __int64 uvarintlen; // x0
  __int64 v8; // x24
  __int64 v9; // x0
  unsigned __int64 v10; // x25
  bool v11; // cf
  unsigned __int64 v12; // x21
  __int64 v13; // x23
  unsigned __int64 v14; // x24
  unsigned __int64 v15; // x21
  __int64 uvarint; // x0
  __int64 *v18; // x8
  __int64 v19; // x9
  unsigned __int64 v20; // [xsp+8h] [xbp-48h] BYREF

  if ( a3 < 3 )
    return -217;
  v6 = a2 + 1;
  uvarintlen = ngtcp2_get_uvarintlen(a2 + 1);
  if ( uvarintlen + 2 > a3 )
    return -217;
  v8 = uvarintlen;
  v9 = ngtcp2_get_uvarintlen(v6 + uvarintlen);
  v10 = v8 + v9 + 1;
  v11 = a3 >= v10;
  v12 = a3 - v10;
  if ( !v11 )
    return -217;
  v13 = v9;
  ngtcp2_get_uvarint(&v20, v6 + v8);
  v14 = v20;
  if ( v12 < v20 )
    return -217;
  *(_QWORD *)a1 = 6;
  v15 = v14 + v10;
  *(_BYTE *)(a1 + 8) = 0;
  *(_DWORD *)(a1 + 12) = 0;
  *(_QWORD *)(a1 + 16) = 0;
  uvarint = ngtcp2_get_uvarint(a1 + 24, v6);
  v18 = *(__int64 **)(a1 + 40);
  v19 = uvarint + v13;
  if ( !v14 )
    v19 = 0;
  *v18 = v19;
  v18[1] = v14;
  *(_QWORD *)(a1 + 32) = v14 != 0;
  if ( uvarint + v13 + v14 - a2 != v15 )
    sub_10052AE40();
  return v15;
}
