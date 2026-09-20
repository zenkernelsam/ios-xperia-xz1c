// _luaL_where @ 0x1004208b8
__int64 __fastcall luaL_where(__int64 a1, __int64 a2)
{
  _BYTE v4[40]; // [xsp+18h] [xbp-98h] BYREF
  int v5; // [xsp+40h] [xbp-70h]

  if ( (unsigned int)lua_getstack(a1, a2, v4) && (lua_getinfo(a1, "Sl", v4), v5 >= 1) )
    return lua_pushfstring(a1, "%s:%d: ");
  else
    return lua_pushstring(a1, "");
}
