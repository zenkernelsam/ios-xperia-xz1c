// _luaL_optnumber @ 0x100421034
double __fastcall luaL_optnumber(__int64 a1, __int64 a2, double a3)
{
  if ( (int)lua_type(a1, a2) < 1 )
    return a3;
  else
    return luaL_checknumber(a1, a2);
}
