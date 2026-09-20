// _ngtcp2_pkt_encode_new_connection_id_frame @ 0x10048fd68
__int64 __fastcall ngtcp2_pkt_encode_new_connection_id_frame(_BYTE *a1, unsigned __int64 a2, unsigned __int64 *a3)
{
  __int64 v6; // x21
  __int64 v7; // x1
  unsigned __int64 v8; // x21
  _BYTE *v9; // x0
  _BYTE *v10; // x0
  __int64 v11; // x0

  v6 = ngtcp2_put_uvarintlen(a3[1], a2);
  v8 = v6 + ngtcp2_put_uvarintlen(a3[2], v7) + a3[3] + 18;
  if ( v8 > a2 )
    return -202;
  *a1 = 24;
  v9 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, a3[1]);
  v10 = (_BYTE *)ngtcp2_put_uvarint(v9, a3[2]);
  *v10 = a3[3];
  v11 = ngtcp2_cpymem(v10 + 1, a3 + 4, a3[3]);
  if ( ngtcp2_cpymem(v11, a3 + 7, 16) - (_QWORD)a1 != v8 )
    sub_10052B110();
  return v8;
}
