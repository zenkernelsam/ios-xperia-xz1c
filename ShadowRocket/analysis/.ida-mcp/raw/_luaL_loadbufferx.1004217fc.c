// _luaL_loadbufferx @ 0x1004217fc
__int64 __fastcall luaL_loadbufferx(__int64 a1, __int64 a2, __int64 a3, const char *a4, __int64 a5)
{
  _QWORD v6[2]; // [xsp+0h] [xbp-10h] BYREF

  v6[0] = a2;
  v6[1] = a3;
  return lua_load(a1, (__int64)sub_100421828, (__int64)v6, a4, a5);
}
