// _luaL_openlibs @ 0x10042ab7c
__int64 __fastcall luaL_openlibs(__int64 a1)
{
  char **v2; // x20
  char *v3; // x2
  __int64 result; // x0

  v2 = &off_100731BA0;
  v3 = (char *)luaopen_base;
  do
  {
    luaL_requiref(a1, *v2, (__int64)v3, 1);
    result = lua_settop(a1, 0xFFFFFFFE);
    v3 = v2[3];
    v2 += 2;
  }
  while ( v3 );
  return result;
}
