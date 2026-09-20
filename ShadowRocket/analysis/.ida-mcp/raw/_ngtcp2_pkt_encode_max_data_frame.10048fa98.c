// _ngtcp2_pkt_encode_max_data_frame @ 0x10048fa98
__int64 __fastcall ngtcp2_pkt_encode_max_data_frame(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  unsigned __int64 v6; // x19

  v6 = ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 8), a2) + 1;
  if ( v6 > a2 )
    return -202;
  *a1 = 16;
  if ( ngtcp2_put_uvarint(a1 + 1, *(_QWORD *)(a3 + 8)) - (_QWORD)a1 != v6 )
    sub_10052B020();
  return v6;
}
