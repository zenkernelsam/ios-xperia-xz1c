// _luaV_mod @ 0x10043b6a4
__int64 __fastcall luaV_mod(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x29
  __int64 v4; // x30

  if ( (unsigned __int64)(a3 + 1) <= 1 )
  {
    if ( a3 )
      return 0;
    luaG_runerror(a1, "attempt to perform 'n%%0'", v3, v4);
  }
  if ( a2 % a3 )
    return a2 % a3 + (a3 & ((a3 ^ a2) >> 63));
  return 0;
}
