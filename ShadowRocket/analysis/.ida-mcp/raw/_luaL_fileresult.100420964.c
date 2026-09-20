// _luaL_fileresult @ 0x100420964
__int64 __fastcall luaL_fileresult(__int64 a1, int a2, __int64 a3)
{
  int *v6; // x0
  __int64 v7; // x20
  __int64 v8; // x20
  char *v9; // x0

  v6 = __error();
  if ( a2 )
  {
    v7 = 1;
    lua_pushboolean(a1, 1);
  }
  else
  {
    v8 = *v6;
    lua_pushnil(a1);
    v9 = strerror(v8);
    if ( a3 )
      lua_pushfstring(a1, "%s: %s");
    else
      lua_pushstring(a1, v9);
    lua_pushinteger(a1, v8);
    return 3;
  }
  return v7;
}
