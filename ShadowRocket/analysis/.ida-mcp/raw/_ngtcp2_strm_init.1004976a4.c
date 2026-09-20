// _ngtcp2_strm_init @ 0x1004976a4
double __fastcall ngtcp2_strm_init(
        __int64 a1,
        __int64 a2,
        int a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  *(_OWORD *)a1 = xmmword_100612730;
  *(_QWORD *)(a1 + 16) = a7;
  *(_OWORD *)(a1 + 24) = 0u;
  *(_OWORD *)(a1 + 40) = 0u;
  *(_QWORD *)(a1 + 56) = a5;
  *(_QWORD *)(a1 + 64) = -1;
  *(_QWORD *)(a1 + 72) = -1;
  *(_OWORD *)(a1 + 80) = xmmword_1006699E0;
  *(_OWORD *)(a1 + 96) = 0u;
  *(_OWORD *)(a1 + 112) = 0u;
  *(_QWORD *)(a1 + 128) = 0;
  *(_QWORD *)(a1 + 136) = a4;
  *(_QWORD *)(a1 + 144) = a4;
  *(_QWORD *)(a1 + 152) = a4;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 168) = a8;
  *(_QWORD *)(a1 + 176) = a2;
  *(_QWORD *)(a1 + 184) = a6;
  *(_QWORD *)(a1 + 192) = 0;
  *(_DWORD *)(a1 + 200) = a3;
  return 0.0;
}
