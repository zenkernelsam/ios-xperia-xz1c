// _lua_len @ 0x10041ffac
__int64 __fastcall lua_len(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 result; // x0

  v3 = sub_10041E7F8(a1, a2);
  result = luaV_objlen(a1, *(_QWORD *)(a1 + 16), v3);
  *(_QWORD *)(a1 + 16) += 16LL;
  return result;
}
