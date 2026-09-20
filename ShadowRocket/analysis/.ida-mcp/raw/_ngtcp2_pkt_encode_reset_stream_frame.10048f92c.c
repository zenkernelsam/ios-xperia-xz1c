// _ngtcp2_pkt_encode_reset_stream_frame @ 0x10048f92c
__int64 __fastcall ngtcp2_pkt_encode_reset_stream_frame(_BYTE *a1, unsigned __int64 a2, unsigned __int64 *a3)
{
  __int64 v6; // x21
  __int64 v7; // x1
  __int64 v8; // x21
  __int64 v9; // x1
  unsigned __int64 v10; // x21
  _BYTE *v11; // x0
  _BYTE *v12; // x0

  v6 = ngtcp2_put_uvarintlen(a3[1], a2);
  v8 = v6 + ngtcp2_put_uvarintlen(a3[2], v7);
  v10 = v8 + ngtcp2_put_uvarintlen(a3[3], v9) + 1;
  if ( v10 > a2 )
    return -202;
  *a1 = 4;
  v11 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, a3[1]);
  v12 = (_BYTE *)ngtcp2_put_uvarint(v11, a3[2]);
  if ( ngtcp2_put_uvarint(v12, a3[3]) - (_QWORD)a1 != v10 )
    sub_10052AFD0();
  return v10;
}
