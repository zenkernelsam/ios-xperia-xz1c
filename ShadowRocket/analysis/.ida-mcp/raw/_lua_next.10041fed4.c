// _lua_next @ 0x10041fed4
__int64 __fastcall lua_next(__int64 a1, __int64 a2)
{
  _QWORD *v3; // x0
  __int64 result; // x0
  __int64 v5; // x9

  v3 = (_QWORD *)sub_10041E7F8(a1, a2);
  result = luaH_next(a1, *v3, *(_QWORD *)(a1 + 16) - 16LL);
  v5 = -16;
  if ( (_DWORD)result )
    v5 = 16;
  *(_QWORD *)(a1 + 16) += v5;
  return result;
}
