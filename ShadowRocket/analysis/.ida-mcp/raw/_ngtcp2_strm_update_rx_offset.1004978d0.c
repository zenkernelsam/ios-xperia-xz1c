// _ngtcp2_strm_update_rx_offset @ 0x1004978d0
void __fastcall ngtcp2_strm_update_rx_offset(__int64 a1, unsigned __int64 a2)
{
  if ( *(_QWORD *)(a1 + 112) )
    ngtcp2_rob_remove_prefix(*(_QWORD *)(a1 + 112), a2);
  else
    *(_QWORD *)(a1 + 120) = a2;
}
