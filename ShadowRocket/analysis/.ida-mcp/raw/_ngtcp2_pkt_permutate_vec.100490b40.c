// _ngtcp2_pkt_permutate_vec @ 0x100490b40
unsigned __int64 __fastcall ngtcp2_pkt_permutate_vec(
        unsigned __int64 result,
        unsigned __int64 a2,
        __int64 a3,
        unsigned __int64 *a4)
{
  unsigned __int64 v6; // x21
  __int64 v7; // x22
  __int128 *v8; // x23
  __int128 v9; // q0
  __int64 v10; // x8

  if ( a2 >= 2 )
  {
    v6 = result;
    v7 = a2 - 1;
    v8 = (__int128 *)(result + 16 * a2 - 16);
    do
    {
      result = ngtcp2_pcg32_rand_n(a4, v7);
      if ( v7 != (unsigned int)result )
      {
        v9 = *v8;
        *v8 = *(_OWORD *)(v6 + 16LL * (unsigned int)result);
        *(_OWORD *)(v6 + 16LL * (unsigned int)result) = v9;
        v10 = *(_QWORD *)(a3 + 8 * v7);
        *(_QWORD *)(a3 + 8 * v7) = *(_QWORD *)(a3 + 8LL * (unsigned int)result);
        *(_QWORD *)(a3 + 8LL * (unsigned int)result) = v10;
      }
      --v8;
      --v7;
    }
    while ( v7 );
  }
  return result;
}
