// _ngtcp2_acktr_empty @ 0x10046eefc
bool __fastcall ngtcp2_acktr_empty(__int64 a1)
{
  __int64 v1; // x0
  __int64 v2; // x1

  v1 = ngtcp2_ksl_begin(a1 + 560);
  return v2 == *(_DWORD *)(v1 + 280) && *(_QWORD *)v1 == 0;
}
