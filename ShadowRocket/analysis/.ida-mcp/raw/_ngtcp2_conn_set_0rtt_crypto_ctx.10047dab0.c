// _ngtcp2_conn_set_0rtt_crypto_ctx @ 0x10047dab0
__n128 __fastcall ngtcp2_conn_set_0rtt_crypto_ctx(__int64 a1, __int64 a2)
{
  __n128 result; // q0
  __int128 v3; // q1

  result = *(__n128 *)a2;
  v3 = *(_OWORD *)(a2 + 16);
  *(_OWORD *)(a1 + 6624) = *(_OWORD *)(a2 + 32);
  *(_OWORD *)(a1 + 6608) = v3;
  *(__n128 *)(a1 + 6592) = result;
  return result;
}
