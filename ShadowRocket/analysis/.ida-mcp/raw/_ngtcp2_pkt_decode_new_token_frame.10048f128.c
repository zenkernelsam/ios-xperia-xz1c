// _ngtcp2_pkt_decode_new_token_frame @ 0x10048f128
__int64 __fastcall ngtcp2_pkt_decode_new_token_frame(_QWORD *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v6; // x22
  bool v7; // cf
  unsigned __int64 v8; // x21
  unsigned __int8 *uvarint; // x0
  unsigned __int64 v10; // x9
  __int64 result; // x0
  unsigned __int8 *v12; // x8
  unsigned __int64 v13; // [xsp+8h] [xbp-28h] BYREF

  if ( a3 < 2 )
    return -217;
  v6 = ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1)) + 1;
  v7 = a3 >= v6;
  v8 = a3 - v6;
  if ( !v7 )
    return -217;
  uvarint = ngtcp2_get_uvarint(&v13, (unsigned __int8 *)(a2 + 1));
  v10 = v13;
  if ( v8 < v13 )
    return -217;
  v12 = uvarint;
  result = v13 + v6;
  a1[1] = v12;
  a1[2] = v10;
  *a1 = 7;
  if ( &v12[v10 - a2] != (unsigned __int8 *)(v10 + v6) )
    sub_10052AE68();
  return result;
}
