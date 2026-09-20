// _ngtcp2_conn_set_retry_aead @ 0x10047da40
__n128 __fastcall ngtcp2_conn_set_retry_aead(__int64 a1, __n128 *a2, _QWORD *a3)
{
  __n128 result; // q0

  if ( *(_QWORD *)(a1 + 7720) )
    sub_1005298B0(a1, a2);
  result = *a2;
  *(__n128 *)(a1 + 7704) = *a2;
  *(_QWORD *)(a1 + 7720) = *a3;
  return result;
}
