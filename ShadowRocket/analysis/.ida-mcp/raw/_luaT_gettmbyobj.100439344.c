// _luaT_gettmbyobj @ 0x100439344
__int64 *__fastcall luaT_gettmbyobj(__int64 a1, _DWORD *a2, unsigned int a3)
{
  __int64 *v3; // x8
  __int64 v4; // x8

  if ( (a2[2] & 0xF) == 7 )
  {
    v3 = (__int64 *)(*(_QWORD *)a2 + 16LL);
  }
  else if ( (a2[2] & 0xF) == 5 )
  {
    v3 = (__int64 *)(*(_QWORD *)a2 + 40LL);
  }
  else
  {
    v3 = (__int64 *)(*(_QWORD *)(a1 + 24) + 8LL * (a2[2] & 0xF) + 440);
  }
  v4 = *v3;
  if ( v4 )
    return luaH_getstr(v4, *(_QWORD *)(*(_QWORD *)(a1 + 24) + 8LL * a3 + 248));
  else
    return &luaO_nilobject_;
}
