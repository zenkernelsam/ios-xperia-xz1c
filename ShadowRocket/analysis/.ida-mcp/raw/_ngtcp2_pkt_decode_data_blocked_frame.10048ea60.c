// _ngtcp2_pkt_decode_data_blocked_frame @ 0x10048ea60
__int64 __fastcall ngtcp2_pkt_decode_data_blocked_frame(_QWORD *a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x19

  if ( a3 < 2 )
    return -217;
  v6 = (unsigned __int8 *)(ngtcp2_get_uvarintlen((_BYTE *)(a2 + 1)) + 1);
  if ( (unsigned __int64)v6 > a3 )
    return -217;
  *a1 = 20;
  if ( &ngtcp2_get_uvarint(a1 + 1, (unsigned __int8 *)(a2 + 1))[-a2] != v6 )
    sub_10052AD50();
  return (__int64)v6;
}
