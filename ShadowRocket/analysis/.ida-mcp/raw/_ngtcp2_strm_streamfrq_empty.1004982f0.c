// _ngtcp2_strm_streamfrq_empty @ 0x1004982f0
bool __fastcall ngtcp2_strm_streamfrq_empty(__int64 a1)
{
  __int64 v1; // x0

  v1 = *(_QWORD *)(a1 + 40);
  return !v1 || ngtcp2_ksl_len(v1) == 0;
}
