// _onig_codes_byte_at @ 0x1003dd73c
__int64 __fastcall onig_codes_byte_at(__int64 a1, int a2)
{
  return (unsigned __int8)(*(_DWORD *)(a1 + 4LL * (a2 / 3)) >> (16 - 8 * (a2 % 3)));
}
