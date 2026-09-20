// _ngtcp2_dcidtr_bind_zerolen_dcid @ 0x100486b0c
__int64 __fastcall ngtcp2_dcidtr_bind_zerolen_dcid(__int64 a1)
{
  __int64 v1; // x19
  __int128 v3[2]; // [xsp+8h] [xbp-38h] BYREF

  v1 = ngtcp2_ringbuf_push_back(a1 + 1648);
  ngtcp2_cid_zero(v3);
  ngtcp2_dcid_init(v1, 0, v3, 0);
  ngtcp2_dcid_set_path(v1);
  return v1;
}
