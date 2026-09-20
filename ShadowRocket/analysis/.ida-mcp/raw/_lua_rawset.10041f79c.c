// _lua_rawset @ 0x10041f79c
_OWORD *__fastcall lua_rawset(__int64 a1, __int64 a2)
{
  _QWORD *v3; // x0
  __int64 v4; // x20
  _OWORD *result; // x0
  __int64 v6; // x8

  v3 = (_QWORD *)sub_10041E7F8(a1, a2);
  v4 = *v3;
  result = (_OWORD *)luaH_set(a1, *v3, *(_QWORD *)(a1 + 16) - 32LL);
  *result = *(_OWORD *)(*(_QWORD *)(a1 + 16) - 16LL);
  *(_BYTE *)(v4 + 10) = 0;
  v6 = *(_QWORD *)(a1 + 16);
  if ( (*(_BYTE *)(v6 - 8) & 0x40) != 0
    && (*(_BYTE *)(v4 + 9) & 4) != 0
    && (*(_BYTE *)(*(_QWORD *)(v6 - 16) + 9LL) & 3) != 0 )
  {
    result = (_OWORD *)luaC_barrierback_(a1, v4);
    v6 = *(_QWORD *)(a1 + 16);
  }
  *(_QWORD *)(a1 + 16) = v6 - 32;
  return result;
}
