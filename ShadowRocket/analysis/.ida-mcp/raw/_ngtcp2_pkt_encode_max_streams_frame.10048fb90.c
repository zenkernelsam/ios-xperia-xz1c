// _ngtcp2_pkt_encode_max_streams_frame @ 0x10048fb90
__int64 __fastcall ngtcp2_pkt_encode_max_streams_frame(_BYTE *a1, unsigned __int64 a2, _QWORD *a3)
{
  unsigned __int64 v6; // x19

  v6 = ngtcp2_put_uvarintlen(a3[1], a2) + 1;
  if ( v6 > a2 )
    return -202;
  *a1 = *a3;
  if ( ngtcp2_put_uvarint(a1 + 1, a3[1]) - (_QWORD)a1 != v6 )
    sub_10052B070();
  return v6;
}
