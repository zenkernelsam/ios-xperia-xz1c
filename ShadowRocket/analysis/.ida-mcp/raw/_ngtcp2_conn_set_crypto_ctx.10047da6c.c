// _ngtcp2_conn_set_crypto_ctx @ 0x10047da6c
__n128 __fastcall ngtcp2_conn_set_crypto_ctx(__n128 *a1, __n128 *a2)
{
  _OWORD *v2; // x8
  __n128 v3; // q0
  __n128 v4; // q2
  __n128 result; // q0
  __n128 v6; // q1

  v2 = (_OWORD *)a1[44].n128_u64[1];
  if ( !v2 )
    sub_1005298D8(a1, a2);
  v3 = *a2;
  v4 = a2[2];
  v2[31] = a2[1];
  v2[32] = v4;
  v2[30] = v3;
  result = *a2;
  v6 = a2[1];
  a1[77] = a2[2];
  a1[76] = v6;
  a1[75] = result;
  return result;
}
