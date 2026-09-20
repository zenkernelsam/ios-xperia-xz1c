// _lua_touserdata @ 0x10041ede8
__int64 __fastcall lua_touserdata(__int64 a1, __int64 a2)
{
  _DWORD *v2; // x0

  v2 = (_DWORD *)sub_10041E7F8(a1, a2);
  if ( (v2[2] & 0xF) == 2 )
    return *(_QWORD *)v2;
  if ( (v2[2] & 0xF) == 7 )
    return *(_QWORD *)v2 + 40LL;
  return 0;
}
