// _ngtcp2_cc_reno_cc_on_persistent_congestion @ 0x100471b60
__int64 __fastcall ngtcp2_cc_reno_cc_on_persistent_congestion(__int64 a1, _QWORD *a2)
{
  a2[14] = 2LL * a2[18];
  a2[16] = -1;
  return sub_100471B88(a2);
}
