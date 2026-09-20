// _llhttp_set_lenient_optional_cr_before_lf @ 0x100419104
__int64 __fastcall llhttp_set_lenient_optional_cr_before_lf(__int64 result, int a2)
{
  *(_WORD *)(result + 78) = *(_WORD *)(result + 78) & 0xFEFF | ((a2 != 0) << 8);
  return result;
}
