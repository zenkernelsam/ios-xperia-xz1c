// _ngtcp2_pkt_decode_stream_data_blocked_frame @ 0x10048ead8
__int64 __fastcall ngtcp2_pkt_decode_stream_data_blocked_frame(_QWORD *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x22
  __int64 uvarintlen; // x0
  unsigned __int8 *v8; // x20
  unsigned __int8 *uvarint; // x0
  unsigned __int64 v11; // [xsp+8h] [xbp-38h] BYREF

  if ( a3 < 3 )
    return -217;
  v6 = (unsigned __int8 *)(a2 + 1);
  uvarintlen = ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1));
  if ( uvarintlen + 2 > a3 )
    return -217;
  v8 = (unsigned __int8 *)(uvarintlen + ngtcp2_get_uvarintlen(&v6[uvarintlen]) + 1);
  if ( (unsigned __int64)v8 > a3 )
    return -217;
  *a1 = 21;
  uvarint = ngtcp2_get_uvarint(&v11, v6);
  a1[1] = v11;
  if ( &ngtcp2_get_uvarint(a1 + 2, uvarint)[-a2] != v8 )
    sub_10052AD78();
  return (__int64)v8;
}
