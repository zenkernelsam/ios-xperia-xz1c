// _lua_rawseti @ 0x10041f820
__int64 __fastcall lua_rawseti(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x0
  __int64 v6; // x20
  __int64 result; // x0
  __int64 v8; // x8

  v5 = (_QWORD *)sub_10041E7F8(a1, a2);
  v6 = *v5;
  result = luaH_setint(a1, *v5, a3, *(_QWORD *)(a1 + 16) - 16LL);
  v8 = *(_QWORD *)(a1 + 16);
  if ( (*(_BYTE *)(v8 - 8) & 0x40) != 0
    && (*(_BYTE *)(v6 + 9) & 4) != 0
    && (*(_BYTE *)(*(_QWORD *)(v8 - 16) + 9LL) & 3) != 0 )
  {
    result = luaC_barrierback_(a1, v6);
    v8 = *(_QWORD *)(a1 + 16);
  }
  *(_QWORD *)(a1 + 16) = v8 - 16;
  return result;
}
