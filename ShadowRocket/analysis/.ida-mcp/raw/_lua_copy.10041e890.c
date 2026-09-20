// _lua_copy @ 0x10041e890
_OWORD *__fastcall lua_copy(__int64 a1, __int64 a2, __int64 a3)
{
  _BYTE *v5; // x20
  _OWORD *result; // x0

  v5 = (_BYTE *)((__int64 (*)(void))sub_10041E7F8)();
  result = (_OWORD *)sub_10041E7F8(a1, a3);
  *result = *(_OWORD *)v5;
  if ( (int)a3 <= -1001001
    && (v5[8] & 0x40) != 0
    && (*(_BYTE *)(***(_QWORD ***)(a1 + 32) + 9LL) & 4) != 0
    && (*(_BYTE *)(*(_QWORD *)v5 + 9LL) & 3) != 0 )
  {
    return (_OWORD *)luaC_barrier_(a1);
  }
  return result;
}
