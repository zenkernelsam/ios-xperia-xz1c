// _ngtcp2_cc_cubic_init @ 0x100471c1c
__int64 __fastcall ngtcp2_cc_cubic_init(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  *(_QWORD *)(a1 + 16) = 0;
  *(_QWORD *)(a1 + 24) = ngtcp2_cc_cubic_cc_congestion_event;
  *(_QWORD *)a1 = a2;
  *(_QWORD *)(a1 + 8) = 0;
  *(_QWORD *)(a1 + 32) = ngtcp2_cc_cubic_cc_on_spurious_congestion;
  *(_QWORD *)(a1 + 40) = ngtcp2_cc_cubic_cc_on_persistent_congestion;
  *(_QWORD *)(a1 + 48) = ngtcp2_cc_cubic_cc_on_ack_recv;
  *(_QWORD *)(a1 + 56) = 0;
  *(_QWORD *)(a1 + 64) = ngtcp2_cc_cubic_cc_reset;
  *(_QWORD *)(a1 + 72) = a4;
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
  *(_QWORD *)(a1 + 248) = -1;
  *(_QWORD *)(a1 + 256) = -1;
  *(_QWORD *)(a1 + 232) = 0;
  *(_QWORD *)(a1 + 240) = -1;
  *(_QWORD *)(a1 + 264) = 0;
  *(_QWORD *)(a1 + 272) = -1;
  *(_QWORD *)(a1 + 280) = 0;
  *(_QWORD *)(a1 + 288) = 0;
  return sub_1004727A4(a3);
}
