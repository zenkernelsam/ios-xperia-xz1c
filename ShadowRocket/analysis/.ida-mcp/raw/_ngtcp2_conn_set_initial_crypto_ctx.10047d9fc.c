// _ngtcp2_conn_set_initial_crypto_ctx @ 0x10047d9fc
__n128 __fastcall ngtcp2_conn_set_initial_crypto_ctx(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  __n128 result; // q0
  __int128 v4; // q2

  v2 = *(_QWORD *)(a1 + 704);
  if ( !v2 )
    sub_100529860(a1, a2);
  result = *(__n128 *)a2;
  v4 = *(_OWORD *)(a2 + 32);
  *(_OWORD *)(v2 + 496) = *(_OWORD *)(a2 + 16);
  *(_OWORD *)(v2 + 512) = v4;
  *(__n128 *)(v2 + 480) = result;
  return result;
}
