// _ngtcp2_pkt_decode_retire_connection_id_frame @ 0x10048f1bc
__int64 __fastcall ngtcp2_pkt_decode_retire_connection_id_frame(_QWORD *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x19

  if ( a3 < 2 )
    return -217;
  v6 = (unsigned __int8 *)(ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1)) + 1);
  if ( (unsigned __int64)v6 > a3 )
    return -217;
  *a1 = 25;
  if ( &ngtcp2_get_uvarint(a1 + 1, (unsigned __int8 *)(a2 + 1))[-a2] != v6 )
    sub_10052AE90();
  return (__int64)v6;
}
