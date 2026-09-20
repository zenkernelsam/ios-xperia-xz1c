// _ngtcp2_cc_cubic_cc_on_persistent_congestion @ 0x100472030
__int64 __fastcall ngtcp2_cc_cubic_cc_on_persistent_congestion(__int64 a1, _QWORD *a2)
{
  *(_QWORD *)(a1 + 80) = 0;
  *(_QWORD *)(a1 + 88) = 0;
  *(_QWORD *)(a1 + 96) = 0;
  *(_QWORD *)(a1 + 104) = -1;
  *(_OWORD *)(a1 + 112) = xmmword_1006699E0;
  *(_OWORD *)(a1 + 128) = 0u;
  *(_OWORD *)(a1 + 144) = 0u;
  *(_OWORD *)(a1 + 160) = 0u;
  *(_QWORD *)(a1 + 176) = -1;
  *(_OWORD *)(a1 + 184) = xmmword_1006699E0;
  *(_OWORD *)(a1 + 200) = 0u;
  *(_OWORD *)(a1 + 216) = 0u;
  *(_QWORD *)(a1 + 232) = 0;
  *(_QWORD *)(a1 + 240) = -1;
  *(_QWORD *)(a1 + 248) = -1;
  *(_QWORD *)(a1 + 256) = -1;
  *(_QWORD *)(a1 + 264) = 0;
  *(_QWORD *)(a1 + 272) = -1;
  *(_QWORD *)(a1 + 280) = 0;
  *(_QWORD *)(a1 + 288) = 0;
  sub_1004727A4(a2);
  a2[14] = 2LL * a2[18];
  a2[16] = -1;
  return sub_100471B88(a2);
}
