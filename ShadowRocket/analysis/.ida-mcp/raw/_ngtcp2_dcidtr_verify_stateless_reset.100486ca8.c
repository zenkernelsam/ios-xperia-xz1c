// _ngtcp2_dcidtr_verify_stateless_reset @ 0x100486ca8
__int64 __fastcall ngtcp2_dcidtr_verify_stateless_reset(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x23
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 result; // x0

  v3 = *(_QWORD *)(a1 + 1688);
  if ( !v3 )
    return 4294967095LL;
  v7 = 0;
  while ( 1 )
  {
    v8 = ngtcp2_ringbuf_get(a1 + 1648, v7);
    result = ngtcp2_dcid_verify_stateless_reset_token(v8, a2, a3);
    if ( !(_DWORD)result )
      break;
    if ( v3 == ++v7 )
      return 4294967095LL;
  }
  return result;
}
