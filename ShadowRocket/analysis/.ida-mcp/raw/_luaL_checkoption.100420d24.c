// _luaL_checkoption @ 0x100420d24
__int64 __fastcall luaL_checkoption(__int64 a1, __int64 a2, const char *a3, const char **a4)
{
  const char *v7; // x21
  const char *v8; // x0
  __int64 v9; // x23
  const char **v10; // x22

  if ( !a3 || (v7 = a3, (int)lua_type(a1, a2) >= 1) )
    v7 = (const char *)luaL_checklstring(a1, a2, 0);
  v8 = *a4;
  if ( *a4 )
  {
    v9 = 0;
    v10 = a4 + 1;
    while ( strcmp(v8, v7) )
    {
      v8 = v10[v9++];
      if ( !v8 )
        goto LABEL_8;
    }
    return v9;
  }
  else
  {
LABEL_8:
    lua_pushfstring(a1, "invalid option '%s'");
    return luaL_argerror(a1, a2);
  }
}
