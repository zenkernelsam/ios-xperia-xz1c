// _nghttp3_gaptr_init @ 0x100464884
__int64 __fastcall nghttp3_gaptr_init(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp3_ksl_init(a1, sub_1004648C4, nghttp3_ksl_range_search, 16, a2);
  *(_QWORD *)(a1 + 128) = a2;
  return result;
}
