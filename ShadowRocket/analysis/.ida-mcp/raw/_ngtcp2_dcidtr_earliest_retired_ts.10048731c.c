// _ngtcp2_dcidtr_earliest_retired_ts @ 0x10048731c
__int64 __fastcall ngtcp2_dcidtr_earliest_retired_ts(__int64 a1)
{
  if ( *(_QWORD *)(a1 + 2536) )
    return *(_QWORD *)(ngtcp2_ringbuf_get(a1 + 2496, 0) + 136);
  else
    return -1;
}
