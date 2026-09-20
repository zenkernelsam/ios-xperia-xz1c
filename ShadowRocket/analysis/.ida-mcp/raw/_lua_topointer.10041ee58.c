// _lua_topointer @ 0x10041ee58
__int64 __fastcall lua_topointer(__int64 a1, __int64 a2)
{
  _DWORD *v2; // x8
  __int64 result; // x0
  unsigned int v4; // w9

  v2 = (_DWORD *)sub_10041E7F8(a1, a2);
  result = 0;
  v4 = v2[2] & 0x3F;
  if ( v4 <= 6 )
  {
    if ( v4 != 2 && v4 != 5 && v4 != 6 )
      return result;
    return *(_QWORD *)v2;
  }
  if ( (v2[2] & 0x3Fu) > 0x15 )
  {
    if ( v4 != 22 && v4 != 38 )
      return result;
    return *(_QWORD *)v2;
  }
  if ( v4 == 7 )
    return *(_QWORD *)v2 + 40LL;
  if ( v4 == 8 )
    return *(_QWORD *)v2;
  return result;
}
