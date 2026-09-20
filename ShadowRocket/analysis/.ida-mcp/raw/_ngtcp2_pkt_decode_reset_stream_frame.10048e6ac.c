// _ngtcp2_pkt_decode_reset_stream_frame @ 0x10048e6ac
__int64 __fastcall ngtcp2_pkt_decode_reset_stream_frame(_QWORD *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x22
  __int64 uvarintlen; // x0
  __int64 v8; // x24
  unsigned __int8 *v9; // x21
  __int64 v10; // x0
  unsigned __int64 v11; // x24
  unsigned __int8 *v12; // x21
  unsigned __int8 *uvarint; // x0
  unsigned __int8 *v15; // x0
  unsigned __int64 v16; // [xsp+8h] [xbp-38h] BYREF

  if ( a3 < 4 )
    return -217;
  v6 = (unsigned __int8 *)(a2 + 1);
  uvarintlen = ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1));
  if ( uvarintlen + 3 > a3 )
    return -217;
  v8 = uvarintlen;
  v9 = &v6[uvarintlen];
  v10 = ngtcp2_get_uvarintlen(&v6[uvarintlen]);
  v11 = v8 + v10 + 2;
  if ( v11 > a3 )
    return -217;
  v12 = (unsigned __int8 *)(v11 + ngtcp2_get_uvarintlen(&v9[v10]) - 1);
  if ( (unsigned __int64)v12 > a3 )
    return -217;
  *a1 = 4;
  uvarint = ngtcp2_get_uvarint(&v16, v6);
  a1[1] = v16;
  v15 = ngtcp2_get_uvarint(a1 + 2, uvarint);
  if ( &ngtcp2_get_uvarint(a1 + 3, v15)[-a2] != v12 )
    sub_10052AC88();
  return (__int64)v12;
}
