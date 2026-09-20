// _ngtcp2_rtb_reset_cc_state @ 0x100496a24
__int64 __fastcall ngtcp2_rtb_reset_cc_state(__int64 result, __int64 a2)
{
  *(_QWORD *)(result + 224) = a2;
  *(_QWORD *)(result + 232) = 0;
  return result;
}
