// _ngtcp2_rtb_init @ 0x100494944
double __fastcall ngtcp2_rtb_init(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  *(_QWORD *)a1 = a8;
  *(_QWORD *)(a1 + 8) = a7;
  ngtcp2_ksl_init((_QWORD *)(a1 + 16), (__int64)sub_1004949D0, (__int64)ngtcp2_ksl_int64_greater_search, 8u, a9);
  *(_QWORD *)(a1 + 144) = a2;
  *(_QWORD *)(a1 + 152) = a3;
  *(_QWORD *)(a1 + 160) = a5;
  *(_QWORD *)(a1 + 168) = a6;
  *(_QWORD *)(a1 + 176) = a9;
  *(_QWORD *)(a1 + 184) = -1;
  *(_OWORD *)(a1 + 192) = 0u;
  *(_OWORD *)(a1 + 208) = 0u;
  *(_QWORD *)(a1 + 224) = a4;
  *(_QWORD *)(a1 + 232) = 0;
  *(_QWORD *)(a1 + 240) = 0;
  *(_QWORD *)(a1 + 248) = 0;
  return 0.0;
}
