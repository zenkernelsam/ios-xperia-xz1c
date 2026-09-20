// _ngtcp2_pkt_remove_vec_partial @ 0x100490bd4
__int64 __fastcall ngtcp2_pkt_remove_vec_partial(
        __int64 a1,
        _QWORD *a2,
        __int64 a3,
        _QWORD *a4,
        unsigned __int64 *a5,
        _QWORD *a6)
{
  __int64 v9; // x19
  __int64 v11; // x1

  if ( !a3 )
    sub_10052B430();
  if ( *a2 >= *a6 )
    sub_10052B3B8();
  if ( *a6 + a6[1] > *a2 + a2[1] )
    sub_10052B408();
  v9 = a3;
  ngtcp2_vec_split_at(a1);
  if ( *(_QWORD *)(a1 + 8) != 1 )
  {
    if ( (unsigned __int64)(*(_QWORD *)(a1 + 8) - 1LL) >= 0x1E )
      v11 = 30;
    else
      v11 = *(_QWORD *)(a1 + 8) - 1LL;
    if ( *(_QWORD *)(a1 + 8) <= (unsigned __int64)((unsigned int)ngtcp2_pcg32_rand_n(a5, v11) + 1) )
      sub_10052B3E0();
    ngtcp2_vec_split_at(&a2[2 * v9]);
    a4[v9++] = a2[1] + *a4 + *(_QWORD *)(a1 + 8);
  }
  return v9;
}
