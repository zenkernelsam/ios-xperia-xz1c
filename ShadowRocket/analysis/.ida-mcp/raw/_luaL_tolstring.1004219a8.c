// _luaL_tolstring @ 0x1004219a8
__int64 __fastcall luaL_tolstring(__int64 a1, __int64 a2, _QWORD *a3)
{
  int v7; // w0
  char *v8; // x1
  char *v9; // x1
  int v10; // w0

  if ( !(unsigned int)luaL_callmeta(a1, a2, "__tostring") )
  {
    v7 = lua_type(a1, a2);
    if ( v7 > 2 )
    {
      if ( v7 == 4 )
      {
        lua_pushvalue(a1, a2);
        return lua_tolstring(a1, 0xFFFFFFFFLL, a3);
      }
      if ( v7 == 3 )
      {
        if ( lua_isinteger(a1, a2) )
        {
          lua_tointegerx(a1, a2, 0);
          v9 = "%I";
        }
        else
        {
          lua_tonumberx(a1, a2, 0);
          v9 = "%f";
        }
        goto LABEL_18;
      }
    }
    else
    {
      if ( !v7 )
      {
        v8 = "nil";
LABEL_15:
        lua_pushstring(a1, v8);
        return lua_tolstring(a1, 0xFFFFFFFFLL, a3);
      }
      if ( v7 == 1 )
      {
        if ( (unsigned int)lua_toboolean(a1, a2) )
          v8 = "true";
        else
          v8 = "false";
        goto LABEL_15;
      }
    }
    v10 = lua_type(a1, a2);
    lua_typename(a1, v10);
    lua_topointer(a1, a2);
    v9 = "%s: %p";
LABEL_18:
    lua_pushfstring(a1, v9);
  }
  return lua_tolstring(a1, 0xFFFFFFFFLL, a3);
}
