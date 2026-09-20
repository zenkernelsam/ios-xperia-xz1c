// _luaL_checknumber @ 0x100420fd0
double __fastcall luaL_checknumber(__int64 a1, __int64 a2)
{
  double v4; // d8
  char *v5; // x0
  int v7; // [xsp+Ch] [xbp-24h] BYREF

  v4 = lua_tonumberx(a1, a2, &v7);
  if ( !v7 )
  {
    v5 = lua_typename(a1, 3);
    sub_100420C70(a1, a2, v5);
  }
  return v4;
}
