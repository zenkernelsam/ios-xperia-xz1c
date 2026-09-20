// _lua_setmetatable @ 0x10041f940
__int64 __fastcall lua_setmetatable(__int64 a1, __int64 a2)
{
  _DWORD *v3; // x0
  __int64 v4; // x8
  __int64 v5; // x20

  v3 = (_DWORD *)sub_10041E7F8(a1, a2);
  v4 = *(_QWORD *)(a1 + 16);
  if ( *(_DWORD *)(v4 - 8) )
    v5 = *(_QWORD *)(v4 - 16);
  else
    v5 = 0;
  if ( (v3[2] & 0xF) == 7 )
  {
    *(_QWORD *)(*(_QWORD *)v3 + 16LL) = v5;
    if ( !v5 )
      goto LABEL_14;
  }
  else
  {
    if ( (v3[2] & 0xF) != 5 )
    {
      *(_QWORD *)(*(_QWORD *)(a1 + 24) + 8LL * (v3[2] & 0xF) + 440) = v5;
      goto LABEL_14;
    }
    *(_QWORD *)(*(_QWORD *)v3 + 40LL) = v5;
    if ( !v5 )
      goto LABEL_14;
  }
  if ( (*(_BYTE *)(*(_QWORD *)v3 + 9LL) & 4) != 0 && (*(_BYTE *)(v5 + 9) & 3) != 0 )
    luaC_barrier_(a1);
  luaC_checkfinalizer(a1);
LABEL_14:
  *(_QWORD *)(a1 + 16) -= 16LL;
  return 1;
}
