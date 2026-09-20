// _lua_rawsetp @ 0x10041f8a4
_OWORD *__fastcall lua_rawsetp(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x20
  _OWORD *result; // x0
  __int64 v7; // x8
  __int64 v8; // [xsp+0h] [xbp-30h] BYREF
  int v9; // [xsp+8h] [xbp-28h]

  v5 = *(_QWORD *)sub_10041E7F8(a1, a2);
  v8 = a3;
  v9 = 2;
  result = (_OWORD *)luaH_set(a1, v5, &v8);
  *result = *(_OWORD *)(*(_QWORD *)(a1 + 16) - 16LL);
  v7 = *(_QWORD *)(a1 + 16);
  if ( (*(_BYTE *)(v7 - 8) & 0x40) != 0
    && (*(_BYTE *)(v5 + 9) & 4) != 0
    && (*(_BYTE *)(*(_QWORD *)(v7 - 16) + 9LL) & 3) != 0 )
  {
    result = (_OWORD *)luaC_barrierback_(a1, v5);
    v7 = *(_QWORD *)(a1 + 16);
  }
  *(_QWORD *)(a1 + 16) = v7 - 16;
  return result;
}
