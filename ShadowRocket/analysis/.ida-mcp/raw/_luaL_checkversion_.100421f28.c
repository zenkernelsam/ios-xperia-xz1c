// _luaL_checkversion_ @ 0x100421f28
char *__fastcall luaL_checkversion_(__int64 a1, __int64 a2, double a3)
{
  char *v6; // x20
  char *result; // x0

  v6 = lua_version(a1);
  if ( a2 != 136 )
    luaL_error(a1, "core and library have incompatible numeric types");
  result = lua_version(0);
  if ( v6 != result )
    return (char *)luaL_error(a1, "multiple Lua VMs detected");
  if ( *(double *)v6 != a3 )
    return (char *)luaL_error(a1, "version mismatch: app. needs %f, Lua core provides %f");
  return result;
}
