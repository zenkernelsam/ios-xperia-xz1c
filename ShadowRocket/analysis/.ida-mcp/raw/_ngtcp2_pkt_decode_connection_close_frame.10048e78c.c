// _ngtcp2_pkt_decode_connection_close_frame @ 0x10048e78c
__int64 __fastcall ngtcp2_pkt_decode_connection_close_frame(_QWORD *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x21
  __int64 v7; // x25
  __int64 uvarintlen; // x0
  unsigned __int64 v9; // x26
  unsigned __int8 *v10; // x24
  __int64 v11; // x0
  __int64 v12; // x0
  unsigned __int64 v13; // x27
  bool v14; // cf
  unsigned __int64 v15; // x22
  __int64 v16; // x23
  unsigned __int64 v17; // x26
  __int64 v18; // x22
  unsigned __int8 *uvarint; // x1
  unsigned __int8 *v21; // x8
  unsigned __int64 v22; // [xsp+8h] [xbp-58h] BYREF

  if ( a3 < 3 )
    return -217;
  v6 = a2 + 1;
  v7 = *a2;
  uvarintlen = ngtcp2_get_uvarintlen(a2 + 1);
  v9 = uvarintlen + 2;
  if ( uvarintlen + 2 > a3 )
    return -217;
  v10 = &v6[uvarintlen];
  if ( (_DWORD)v7 == 28 )
  {
    v11 = ngtcp2_get_uvarintlen(&v6[uvarintlen]);
    v9 += v11;
    if ( v9 > a3 )
      return -217;
    v10 += v11;
  }
  v12 = ngtcp2_get_uvarintlen(v10);
  v13 = v9 + v12 - 1;
  v14 = a3 >= v13;
  v15 = a3 - v13;
  if ( !v14 )
    return -217;
  v16 = v12;
  ngtcp2_get_uvarint(&v22, v10);
  v17 = v22;
  if ( v15 < v22 )
    return -217;
  v18 = v22 + v13;
  *a1 = v7;
  uvarint = ngtcp2_get_uvarint(a1 + 1, v6);
  if ( (_DWORD)v7 == 28 )
    uvarint = ngtcp2_get_uvarint(a1 + 2, uvarint);
  else
    a1[2] = 0;
  v21 = &uvarint[v16];
  if ( !v17 )
    v21 = 0;
  a1[3] = v17;
  a1[4] = v21;
  if ( &uvarint[v16 + v17] - a2 != v18 )
    sub_10052ACB0();
  return v18;
}
