// _luaL_checkudata @ 0x100420c24
__int64 __fastcall luaL_checkudata(__int64 a1, __int64 a2, char *a3)
{
  __int64 v6; // x22

  v6 = luaL_testudata(a1, a2, a3);
  if ( !v6 )
    sub_100420C70(a1, a2, a3);
  return v6;
}
