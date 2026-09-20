// _ngtcp2_dcidtr_pop_unused_cid_token @ 0x100487388
__int64 __fastcall ngtcp2_dcidtr_pop_unused_cid_token(__int64 a1, __int64 a2)
{
  __int64 v4; // x0

  if ( !*(_QWORD *)(a1 + 40) )
    sub_10052A670();
  v4 = ngtcp2_ringbuf_get(a1, 0);
  *(_BYTE *)(a2 + 176) = 0;
  ngtcp2_dcid_copy_cid_token(a2, v4);
  return ngtcp2_ringbuf_pop_front(a1);
}
