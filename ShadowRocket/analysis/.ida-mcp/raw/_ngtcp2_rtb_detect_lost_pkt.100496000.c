// _ngtcp2_rtb_detect_lost_pkt @ 0x100496000
__int64 __fastcall ngtcp2_rtb_detect_lost_pkt(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  _QWORD v6[5]; // [xsp+8h] [xbp-28h] BYREF

  memset(v6, 0, 24);
  v6[3] = -1;
  v6[4] = -1;
  return sub_1004957FC(a1, v6, a2, a3, a4, a5);
}
