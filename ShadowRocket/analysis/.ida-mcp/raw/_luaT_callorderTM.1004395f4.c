// _luaT_callorderTM @ 0x1004395f4
__int64 __fastcall luaT_callorderTM(__int64 a1, _DWORD *a2, _DWORD *a3, unsigned int a4)
{
  _DWORD *v5; // x8
  __int64 result; // x0

  if ( !(unsigned int)luaT_callbinTM((_QWORD *)a1, a2, a3, *(_OWORD **)(a1 + 16), a4) )
    return 0xFFFFFFFFLL;
  v5 = *(_DWORD **)(a1 + 16);
  result = (unsigned int)v5[2];
  if ( (_DWORD)result )
    return (_DWORD)result != 1 || *v5 != 0;
  return result;
}
