// _ngtcp2_pkt_encode_connection_close_frame @ 0x10048f9c8
__int64 __fastcall ngtcp2_pkt_encode_connection_close_frame(_BYTE *a1, unsigned __int64 a2, _QWORD *a3)
{
  __int64 v6; // x1
  __int64 v7; // x21
  __int64 v8; // x0
  unsigned __int64 v9; // x21
  _BYTE *v10; // x0
  __int64 v11; // x0
  __int64 v12; // x2

  v7 = ngtcp2_put_uvarintlen(a3[1], a2) + 1;
  if ( *a3 == 28 )
    v8 = ngtcp2_put_uvarintlen(a3[2], v6);
  else
    v8 = 0;
  v9 = v7 + v8 + ngtcp2_put_uvarintlen(a3[3], v6) + a3[3];
  if ( v9 > a2 )
    return -202;
  *a1 = *a3;
  v10 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, a3[1]);
  if ( *a3 == 28 )
    v10 = (_BYTE *)ngtcp2_put_uvarint(v10, a3[2]);
  v11 = ngtcp2_put_uvarint(v10, a3[3]);
  v12 = a3[3];
  if ( v12 )
    v11 = ngtcp2_cpymem(v11, a3[4], v12);
  if ( v11 - (_QWORD)a1 != v9 )
    sub_10052AFF8();
  return v9;
}
