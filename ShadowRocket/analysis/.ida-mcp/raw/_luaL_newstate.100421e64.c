// _luaL_newstate @ 0x100421e64
__int64 luaL_newstate()
{
  __int64 v0; // x0
  __int64 v1; // x19

  v0 = lua_newstate(sub_100421EA8, 0);
  v1 = v0;
  if ( v0 )
    lua_atpanic(v0, (__int64)sub_100421ED0);
  return v1;
}
