// _luaL_newmetatable @ 0x100420ac8
__int64 __fastcall luaL_newmetatable(__int64 a1, char *a2)
{
  if ( (unsigned int)lua_getfield(a1, 4293966296LL, a2) )
    return 0;
  lua_settop(a1, 0xFFFFFFFE);
  lua_createtable(a1, 0, 0);
  lua_pushstring(a1, a2);
  lua_setfield(a1, 4294967294LL, "__name");
  lua_pushvalue(a1, 0xFFFFFFFFLL);
  lua_setfield(a1, 4293966296LL, a2);
  return 1;
}
