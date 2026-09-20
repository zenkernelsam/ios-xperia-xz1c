// _luaL_execresult @ 0x100420a04
__int64 __fastcall luaL_execresult(__int64 a1, int a2)
{
  int v3; // w9
  const char *v4; // x10
  int v5; // w11
  int v6; // w21
  char *v7; // x20

  if ( a2 == -1 )
    return luaL_fileresult(a1, 0, 0);
  v3 = a2 & 0x7F;
  v4 = "signal";
  v5 = BYTE1(a2);
  if ( (a2 & 0x7F) != 0 )
    v5 = a2 & 0x7F;
  else
    v4 = "exit";
  if ( v3 == 127 )
    v6 = a2;
  else
    v6 = v5;
  if ( v3 == 127 )
    v7 = "exit";
  else
    v7 = (char *)v4;
  if ( v6 || *v7 != 101 )
    lua_pushnil(a1);
  else
    lua_pushboolean(a1, 1);
  lua_pushstring(a1, v7);
  lua_pushinteger(a1, v6);
  return 3;
}
