// _ngtcp2_conn_get_initial_crypto_ctx2 @ 0x10047da24
__int64 __fastcall ngtcp2_conn_get_initial_crypto_ctx2(__int64 a1, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(a1 + 704);
  if ( !v2 )
    sub_100529888(a1, a2);
  return v2 + 480;
}
