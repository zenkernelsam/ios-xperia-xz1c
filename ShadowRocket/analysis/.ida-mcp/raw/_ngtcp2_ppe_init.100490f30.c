// _ngtcp2_ppe_init @ 0x100490f30
double __fastcall ngtcp2_ppe_init(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  ngtcp2_buf_init((_QWORD *)a1, a2, a3);
  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_QWORD *)(a1 + 80) = 0;
  *(_QWORD *)(a1 + 32) = a5;
  *(_QWORD *)(a1 + 40) = a4;
  return 0.0;
}
