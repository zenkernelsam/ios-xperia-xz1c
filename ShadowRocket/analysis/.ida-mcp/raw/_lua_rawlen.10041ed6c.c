// _lua_rawlen @ 0x10041ed6c
__int64 __fastcall lua_rawlen(__int64 a1, __int64 a2)
{
  _DWORD *v2; // x8
  __int64 result; // x0
  unsigned int v4; // w9

  v2 = (_DWORD *)sub_10041E7F8(a1, a2);
  result = 0;
  v4 = v2[2] & 0x3F;
  if ( v4 > 6 )
  {
    if ( v4 == 7 )
    {
      return *(_QWORD *)(*(_QWORD *)v2 + 24LL);
    }
    else if ( v4 == 20 )
    {
      return *(_QWORD *)(*(_QWORD *)v2 + 16LL);
    }
  }
  else if ( v4 == 4 )
  {
    return *(unsigned __int8 *)(*(_QWORD *)v2 + 11LL);
  }
  else if ( v4 == 5 )
  {
    return (int)luaH_getn(*(_QWORD *)v2);
  }
  return result;
}
