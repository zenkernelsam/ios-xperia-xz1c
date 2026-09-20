// _lua_rawget @ 0x10041f390
__int64 __fastcall lua_rawget(__int64 a1, __int64 a2)
{
  _QWORD *v3; // x0
  __int64 v4; // x20

  v3 = (_QWORD *)sub_10041E7F8(a1, a2);
  v4 = *(_QWORD *)(a1 + 16);
  *(_OWORD *)(v4 - 16) = *(_OWORD *)luaH_get(*v3, v4 - 16);
  return *(_DWORD *)(*(_QWORD *)(a1 + 16) - 8LL) & 0xF;
}
