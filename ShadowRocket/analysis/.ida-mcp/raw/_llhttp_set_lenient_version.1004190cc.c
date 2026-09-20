// _llhttp_set_lenient_version @ 0x1004190cc
__int64 __fastcall llhttp_set_lenient_version(__int64 result, int a2)
{
  *(_WORD *)(result + 78) = *(_WORD *)(result + 78) & 0xFFEF | (16 * (a2 != 0));
  return result;
}
