// _lua_rawgetp @ 0x10041f42c
__int64 __fastcall lua_rawgetp(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x0
  _OWORD *v6; // x19
  __int64 v7; // x8
  __int64 v9; // [xsp+0h] [xbp-20h] BYREF
  int v10; // [xsp+8h] [xbp-18h]

  v5 = (_QWORD *)sub_10041E7F8(a1, a2);
  v9 = a3;
  v10 = 2;
  v6 = *(_OWORD **)(a1 + 16);
  *v6 = *(_OWORD *)luaH_get(*v5, &v9);
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v7 + 16;
  return *(_DWORD *)(v7 + 8) & 0xF;
}
