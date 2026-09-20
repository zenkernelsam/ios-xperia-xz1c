// _ngtcp2_pv_set_fallback @ 0x1004919f8
void __fastcall ngtcp2_pv_set_fallback(__int64 a1, __int64 a2, __int64 a3)
{
  *(_BYTE *)(a1 + 696) |= 4u;
  ngtcp2_dcid_copy(a1 + 216, a2);
  *(_QWORD *)(a1 + 664) = a3;
}
