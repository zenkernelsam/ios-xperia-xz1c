// _ngtcp2_callbackslen_version @ 0x1004717bc
__int64 __fastcall ngtcp2_callbackslen_version(int a1)
{
  __int64 v2; // x0

  if ( (unsigned int)(a1 - 1) < 5 )
    return qword_10066F9D8[a1 - 1];
  v2 = ngtcp2_unreachable_fail("ngtcp2_callbacks.c", 79, "ngtcp2_callbackslen_version");
  return ngtcp2_cc_compute_initcwnd(v2);
}
