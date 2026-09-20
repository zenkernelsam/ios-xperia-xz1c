// _lua_rawgeti @ 0x10041f3d4
__int64 __fastcall lua_rawgeti(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x0
  _OWORD *v6; // x21
  __int64 v7; // x8

  v5 = (_QWORD *)sub_10041E7F8(a1, a2);
  v6 = *(_OWORD **)(a1 + 16);
  *v6 = *(_OWORD *)luaH_getint(*v5, a3);
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v7 + 16;
  return *(_DWORD *)(v7 + 8) & 0xF;
}
