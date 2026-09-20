// _ngtcp2_pkt_split_vec_at @ 0x1004907c4
__int64 __fastcall ngtcp2_pkt_split_vec_at(__int64 a1, __int64 a2, _QWORD *a3, unsigned __int64 a4)
{
  if ( *(_QWORD *)(a1 + 8) <= a4 )
    sub_10052B368();
  ngtcp2_vec_split_at(a1 + 16 * a2);
  a3[a2] = *a3 + a4;
  return a2 + 1;
}
