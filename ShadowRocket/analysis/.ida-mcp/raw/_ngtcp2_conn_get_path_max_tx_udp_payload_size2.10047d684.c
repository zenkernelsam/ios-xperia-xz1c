// _ngtcp2_conn_get_path_max_tx_udp_payload_size2 @ 0x10047d684
__int64 __fastcall ngtcp2_conn_get_path_max_tx_udp_payload_size2(__int64 a1)
{
  __int64 v1; // x8

  v1 = 6752;
  if ( !*(_BYTE *)(a1 + 6816) )
    v1 = 2464;
  return *(_QWORD *)(a1 + v1);
}
