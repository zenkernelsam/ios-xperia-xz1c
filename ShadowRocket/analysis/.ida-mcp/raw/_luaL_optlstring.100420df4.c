// _luaL_optlstring @ 0x100420df4
__int64 __fastcall luaL_optlstring(__int64 a1, __int64 a2, const char *a3, size_t *a4)
{
  size_t v9; // x0

  if ( (int)lua_type(a1, a2) > 0 )
    return luaL_checklstring(a1, a2, a4);
  if ( a4 )
  {
    if ( a3 )
      v9 = strlen(a3);
    else
      v9 = 0;
    *a4 = v9;
  }
  return (__int64)a3;
}
