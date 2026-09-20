// _ngtcp2_pkt_decode_new_connection_id_frame @ 0x10048ec08
__int64 __fastcall ngtcp2_pkt_decode_new_connection_id_frame(unsigned __int64 *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x22
  __int64 uvarintlen; // x0
  __int64 v8; // x23
  unsigned __int8 *v9; // x20
  __int64 v10; // x0
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x23
  unsigned __int64 v13; // x20
  unsigned __int8 *uvarint; // x0
  unsigned __int8 *v16; // x22

  if ( a3 < 0x14 )
    return -217;
  v6 = (unsigned __int8 *)(a2 + 1);
  uvarintlen = ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1));
  if ( uvarintlen + 19 > a3 )
    return -217;
  v8 = uvarintlen;
  v9 = &v6[uvarintlen];
  v10 = ngtcp2_get_uvarintlen(&v6[uvarintlen]);
  v11 = v8 + v10 + 18;
  if ( v11 > a3 )
    return -217;
  v12 = v9[v10];
  if ( (unsigned int)(v12 - 21) < 0xFFFFFFEC )
    return -217;
  v13 = v11 + v12;
  if ( v11 + v12 > a3 )
    return -217;
  *a1 = 24;
  uvarint = ngtcp2_get_uvarint(a1 + 1, v6);
  v16 = ngtcp2_get_uvarint(a1 + 2, uvarint) + 1;
  ngtcp2_cid_init(a1 + 3, (__int64)v16, v12);
  if ( ngtcp2_get_bytes(a1 + 7, &v16[v12], 16) - a2 != v13 )
    sub_10052ADC8();
  return v13;
}
