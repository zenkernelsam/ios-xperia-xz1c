// _ngtcp2_strm_get_acked_offset @ 0x100498410
__int64 __fastcall ngtcp2_strm_get_acked_offset(__int64 a1)
{
  if ( *(_QWORD *)(a1 + 24) )
    return ngtcp2_gaptr_first_gap_offset(*(_QWORD *)(a1 + 24));
  else
    return *(_QWORD *)(a1 + 32);
}
