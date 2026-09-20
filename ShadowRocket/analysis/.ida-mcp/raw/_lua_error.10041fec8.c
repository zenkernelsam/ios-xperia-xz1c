// _lua_error @ 0x10041fec8
__int64 lua_error()
{
  __int64 v0; // x0

  v0 = luaG_errormsg();
  return lua_next(v0);
}
