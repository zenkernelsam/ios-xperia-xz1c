// _ngtcp2_pkt_decode_streams_blocked_frame @ 0x10048eb90
__int64 __fastcall ngtcp2_pkt_decode_streams_blocked_frame(_QWORD *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x19

  if ( a3 < 2 )
    return -217;
  v6 = (unsigned __int8 *)(ngtcp2_get_uvarintlen(a2 + 1) + 1);
  if ( (unsigned __int64)v6 > a3 )
    return -217;
  *a1 = *a2;
  if ( (unsigned __int8 *)(ngtcp2_get_uvarint(a1 + 1, a2 + 1) - a2) != v6 )
    sub_10052ADA0();
  return (__int64)v6;
}
