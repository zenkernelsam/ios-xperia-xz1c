// _llhttp_set_lenient_optional_lf_after_cr @ 0x1004190e8
__int64 __fastcall llhttp_set_lenient_optional_lf_after_cr(__int64 result, int a2)
{
  *(_WORD *)(result + 78) = *(_WORD *)(result + 78) & 0xFFBF | ((a2 != 0) << 6);
  return result;
}
