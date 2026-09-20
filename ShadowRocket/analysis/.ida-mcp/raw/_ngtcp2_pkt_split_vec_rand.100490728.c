// _ngtcp2_pkt_split_vec_rand @ 0x100490728
unsigned __int64 __fastcall ngtcp2_pkt_split_vec_rand(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        unsigned __int64 *a4,
        __int64 a5)
{
  __int64 v6; // x20
  unsigned int v10; // w0
  __int64 v11; // x24
  unsigned __int64 v12; // x25

  if ( a5 )
  {
    v6 = a5;
    do
    {
      v10 = ngtcp2_pcg32_rand_n(a4, a2);
      if ( a2 <= v10 )
        sub_10052B340();
      v11 = v10;
      v12 = *(_QWORD *)(a1 + 16LL * v10 + 8);
      if ( v12 >= 2 )
      {
        ngtcp2_vec_split_at(a1 + 16 * a2);
        *(_QWORD *)(a3 + 8 * a2++) = *(_QWORD *)(a3 + 8 * v11) + (v12 >> 1);
      }
      --v6;
    }
    while ( v6 );
  }
  return a2;
}
