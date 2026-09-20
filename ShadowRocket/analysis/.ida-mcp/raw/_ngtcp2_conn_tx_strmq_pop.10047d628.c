// _ngtcp2_conn_tx_strmq_pop @ 0x10047d628
__int64 __fastcall ngtcp2_conn_tx_strmq_pop(__int64 a1)
{
  __int64 v2; // x0
  _QWORD *v3; // x20
  __int64 result; // x0

  v2 = ngtcp2_conn_tx_strmq_top(a1);
  if ( !v2 )
    sub_1005297E8();
  v3 = (_QWORD *)v2;
  result = ngtcp2_pq_pop(a1 + 5912);
  *v3 = -1;
  return result;
}
