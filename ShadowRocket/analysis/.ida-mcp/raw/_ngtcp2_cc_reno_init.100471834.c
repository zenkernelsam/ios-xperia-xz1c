// _ngtcp2_cc_reno_init @ 0x100471834
__int64 __fastcall ngtcp2_cc_reno_init(_QWORD *a1, __int64 a2, __int64 a3)
{
  *a1 = a2;
  a1[1] = ngtcp2_cc_reno_cc_on_pkt_acked;
  a1[2] = 0;
  a1[3] = ngtcp2_cc_reno_cc_congestion_event;
  a1[4] = 0;
  a1[5] = ngtcp2_cc_reno_cc_on_persistent_congestion;
  a1[6] = 0;
  a1[7] = 0;
  a1[8] = ngtcp2_cc_reno_cc_reset;
  a1[9] = 0;
  return sub_1004727A4(a3);
}
