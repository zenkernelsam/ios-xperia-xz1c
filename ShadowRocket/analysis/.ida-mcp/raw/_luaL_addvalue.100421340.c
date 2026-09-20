// _luaL_addvalue @ 0x100421340
__int64 __fastcall luaL_addvalue(__int64 a1)
{
  __int64 v2; // x19
  const void *v3; // x21
  size_t v4; // x22
  char *v5; // x0
  __int64 v6; // x1
  size_t v8; // [xsp+8h] [xbp-38h] BYREF

  v2 = *(_QWORD *)(a1 + 24);
  v3 = (const void *)lua_tolstring(v2, 0xFFFFFFFFLL, &v8);
  if ( *(_QWORD *)a1 != a1 + 32 )
    lua_rotate(v2, 4294967294LL, 1);
  v4 = v8;
  v5 = luaL_prepbuffsize((const void **)a1, v8);
  memcpy(v5, v3, v4);
  *(_QWORD *)(a1 + 16) += v4;
  if ( *(_QWORD *)a1 == a1 + 32 )
    v6 = 0xFFFFFFFFLL;
  else
    v6 = 4294967294LL;
  lua_rotate(v2, v6, -1);
  return lua_settop(v2, 0xFFFFFFFE);
}
