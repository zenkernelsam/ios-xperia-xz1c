// _lua_tothread @ 0x10041ee2c
__int64 __fastcall lua_tothread(__int64 a1, __int64 a2)
{
  _DWORD *v2; // x0

  v2 = (_DWORD *)sub_10041E7F8(a1, a2);
  if ( v2[2] == 72 )
    return *(_QWORD *)v2;
  else
    return 0;
}
