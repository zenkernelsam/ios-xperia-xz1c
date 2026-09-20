// _luaV_div @ 0x10043b654
__int64 __fastcall luaV_div(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x29
  __int64 v4; // x30
  __int64 result; // x0
  __int64 v6; // x0

  if ( (unsigned __int64)(a3 + 1) > 1 )
  {
    result = a2 / a3;
    if ( (a3 ^ a2) < 0 )
      result -= a2 != result * a3;
  }
  else if ( a3 )
  {
    return -a2;
  }
  else
  {
    v6 = luaG_runerror(a1, "attempt to divide by zero", v3, v4);
    return luaV_mod(v6);
  }
  return result;
}
