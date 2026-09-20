// _ngtcp2_pkt_encode_stream_data_blocked_frame @ 0x10048fc70
__int64 __fastcall ngtcp2_pkt_encode_stream_data_blocked_frame(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v6; // x20
  __int64 v7; // x1
  unsigned __int64 v8; // x20
  _BYTE *v9; // x0

  v6 = ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 8), a2);
  v8 = v6 + ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 16), v7) + 1;
  if ( v8 > a2 )
    return -202;
  *a1 = 21;
  v9 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, *(_QWORD *)(a3 + 8));
  if ( ngtcp2_put_uvarint(v9, *(_QWORD *)(a3 + 16)) - (_QWORD)a1 != v8 )
    sub_10052B0C0();
  return v8;
}
