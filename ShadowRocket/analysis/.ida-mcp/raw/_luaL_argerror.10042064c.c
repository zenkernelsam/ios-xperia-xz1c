// _luaL_argerror @ 0x10042064c
__int64 __fastcall luaL_argerror(__int64 a1, int a2)
{
  const char *v4; // x0
  const char *v5; // x1
  _BYTE v7[8]; // [xsp+18h] [xbp-A8h] BYREF
  const char *v8; // [xsp+20h] [xbp-A0h]
  char *__s1; // [xsp+28h] [xbp-98h]

  if ( (unsigned int)lua_getstack(a1, 0, v7) )
  {
    lua_getinfo(a1, "n", v7);
    if ( !strcmp(__s1, "method") && a2 == 1 )
    {
      v5 = "calling '%s' on bad self (%s)";
    }
    else
    {
      if ( !v8 )
      {
        if ( (unsigned int)sub_1004207BC(a1, v7) )
          v4 = (const char *)lua_tolstring(a1, 0xFFFFFFFFLL, 0);
        else
          v4 = "?";
        v8 = v4;
      }
      v5 = "bad argument #%d to '%s' (%s)";
    }
  }
  else
  {
    v5 = "bad argument #%d (%s)";
  }
  return luaL_error(a1, v5);
}
