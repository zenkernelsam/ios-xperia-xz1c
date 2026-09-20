// _ngtcp2_dcidtr_pop_unused @ 0x1004873d0
__int64 __fastcall ngtcp2_dcidtr_pop_unused(__int64 a1, __int64 a2)
{
  __int64 v4; // x0

  if ( !*(_QWORD *)(a1 + 40) )
    sub_10052A698();
  v4 = ngtcp2_ringbuf_get(a1, 0);
  ngtcp2_dcid_copy(a2, v4);
  return ngtcp2_ringbuf_pop_front(a1);
}
