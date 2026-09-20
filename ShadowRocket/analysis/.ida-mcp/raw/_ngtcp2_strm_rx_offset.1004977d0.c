// _ngtcp2_strm_rx_offset @ 0x1004977d0
__int64 __fastcall ngtcp2_strm_rx_offset(__int64 a1)
{
  if ( *(_QWORD *)(a1 + 112) )
    return ngtcp2_rob_first_gap_offset(*(_QWORD *)(a1 + 112));
  else
    return *(_QWORD *)(a1 + 120);
}
