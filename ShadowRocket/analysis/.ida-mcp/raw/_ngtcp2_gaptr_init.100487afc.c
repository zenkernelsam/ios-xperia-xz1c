// _ngtcp2_gaptr_init @ 0x100487afc
__int64 __fastcall ngtcp2_gaptr_init(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = ngtcp2_ksl_init(a1, sub_100487B3C, ngtcp2_ksl_range_search, 16, a2);
  *(_QWORD *)(a1 + 128) = a2;
  return result;
}
