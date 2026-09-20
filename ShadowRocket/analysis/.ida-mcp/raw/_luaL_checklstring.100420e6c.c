// _luaL_checklstring @ 0x100420e6c
__int64 __fastcall luaL_checklstring(__int64 a1, __int64 a2, _QWORD *a3)
{
  __int64 v5; // x21
  char *v6; // x0

  v5 = lua_tolstring(a1, a2, a3);
  if ( !v5 )
  {
    v6 = lua_typename(a1, 4);
    sub_100420C70(a1, a2, v6);
  }
  return v5;
}
