// _ngtcp2_pmtud_probe_sent @ 0x100490dd8
__int64 __fastcall ngtcp2_pmtud_probe_sent(__int64 result, __int64 a2, __int64 a3)
{
  unsigned __int64 v3; // x8
  __int64 v4; // x9

  v3 = *(_QWORD *)(result + 16) + 1LL;
  v4 = 3 * a2;
  if ( v3 < 3 )
    v4 = a2;
  *(_QWORD *)(result + 16) = v3;
  *(_QWORD *)(result + 24) = v4 + a3;
  return result;
}
