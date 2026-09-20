// _luaL_setfuncs @ 0x100421b04
__int64 __fastcall luaL_setfuncs(_QWORD *a1, __int64 a2, __int64 a3)
{
  int v6; // w24
  __int64 v7; // t1

  luaL_checkstack(a1, a3, (__int64)"too many upvalues");
  if ( *(_QWORD *)a2 )
  {
    do
    {
      if ( (int)a3 >= 1 )
      {
        v6 = a3;
        do
        {
          lua_pushvalue((__int64)a1, (unsigned int)-(int)a3);
          --v6;
        }
        while ( v6 );
      }
      lua_pushcclosure((__int64)a1, *(_QWORD *)(a2 + 8), a3);
      lua_setfield((__int64)a1, (unsigned int)(-2 - a3), *(char **)a2);
      v7 = *(_QWORD *)(a2 + 16);
      a2 += 16;
    }
    while ( v7 );
  }
  return lua_settop((__int64)a1, ~(_DWORD)a3);
}
