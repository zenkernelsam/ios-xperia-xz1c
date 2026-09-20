// _luaO_hexavalue @ 0x10042f750
__int64 __fastcall luaO_hexavalue(int a1)
{
  if ( (luai_ctype_[a1 + 1] & 2) != 0 )
    return (unsigned int)(a1 - 48);
  else
    return (a1 | 0x20u) - 87;
}
