// _jvp_codepoint_is_whitespace @ 0x1003cf154
bool __fastcall jvp_codepoint_is_whitespace(int a1)
{
  __int64 v1; // x8

  v1 = 1;
  if ( a1 > 132 )
  {
    if ( a1 == 133 || a1 == 160 || a1 == 5760 )
      return v1;
  }
  else if ( (unsigned int)a1 <= 0x20 && ((1LL << a1) & 0x100003E00LL) != 0 )
  {
    return v1;
  }
  return (unsigned int)(a1 - 0x2000) < 0xB
      || (unsigned int)(a1 - 8232) <= 0x37 && ((1LL << ((unsigned __int8)a1 - 40)) & 0x80000000000083LL) != 0
      || a1 == 12288;
}
