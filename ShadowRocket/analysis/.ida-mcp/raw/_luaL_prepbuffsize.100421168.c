// _luaL_prepbuffsize @ 0x100421168
char *__fastcall luaL_prepbuffsize(const void **a1, unsigned __int64 a2)
{
  unsigned __int64 v3; // x8
  char *v4; // x9
  __int64 v5; // x20
  __int64 v6; // x9
  unsigned __int64 v7; // x21
  unsigned __int64 v8; // x8
  bool v9; // cf
  char *v10; // x22

  v4 = (char *)a1[1];
  v3 = (unsigned __int64)a1[2];
  if ( (unsigned __int64)&v4[-v3] >= a2 )
  {
    v10 = (char *)*a1;
  }
  else
  {
    v5 = (__int64)a1[3];
    v6 = 2LL * (_QWORD)v4;
    if ( v6 - v3 >= a2 )
      v7 = v6;
    else
      v7 = v3 + a2;
    v9 = v7 >= v3;
    v8 = v7 - v3;
    v9 = v9 && v8 >= a2;
    if ( !v9 )
      luaL_error((__int64)a1[3], "buffer too large");
    v10 = (char *)lua_newuserdata(v5, v7);
    memcpy(v10, *a1, (size_t)a1[2]);
    if ( *a1 != a1 + 4 )
    {
      lua_rotate(v5, 4294967294LL, -1);
      lua_settop(v5, 0xFFFFFFFE);
    }
    *a1 = v10;
    a1[1] = (const void *)v7;
    v3 = (unsigned __int64)a1[2];
  }
  return &v10[v3];
}
