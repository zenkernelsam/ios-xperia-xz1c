// _masque_quic_next_timeout @ 0x10044a480
__int64 __fastcall masque_quic_next_timeout(__int64 a1, unsigned __int64 a2)
{
  __int64 v2; // x0
  unsigned __int64 expiry; // x0
  __int64 v5; // x8

  if ( !a1 )
    return -1;
  v2 = *(_QWORD *)(a1 + 528);
  if ( !v2 )
    return -1;
  expiry = ngtcp2_conn_get_expiry(v2, a2);
  v5 = expiry - a2;
  if ( expiry < a2 )
    v5 = 0;
  if ( expiry == -1 )
    return 0x7FFFFFFFFFFFFFFFLL;
  else
    return v5;
}
