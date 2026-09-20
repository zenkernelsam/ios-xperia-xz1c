// _ngtcp2_dcidtr_push_unused @ 0x10048734c
__int64 __fastcall ngtcp2_dcidtr_push_unused(__int64 a1, __int64 a2, __int128 *a3, _OWORD *a4)
{
  __int64 v7; // x0

  v7 = ngtcp2_ringbuf_push_back(a1);
  return ngtcp2_dcid_init(v7, a2, a3, a4);
}
