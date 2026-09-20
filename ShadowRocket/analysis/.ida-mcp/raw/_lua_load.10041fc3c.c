// _lua_load @ 0x10041fc3c
__int64 __fastcall lua_load(__int64 a1, __int64 a2, __int64 a3, const char *a4, __int64 a5)
{
  const char *v7; // x21
  __int64 v8; // x20
  __int64 v10; // x21
  __int64 *v11; // x8
  _QWORD *v12; // x8
  _QWORD *v13; // x9
  __int64 v14; // t1
  _BYTE v15[40]; // [xsp+8h] [xbp-48h] BYREF

  if ( a4 )
    v7 = a4;
  else
    v7 = "?";
  luaZ_init(a1, v15, a2, a3);
  v8 = luaD_protectedparser(a1, v15, v7, a5);
  if ( !(_DWORD)v8 )
  {
    v10 = *(_QWORD *)(*(_QWORD *)(a1 + 16) - 16LL);
    if ( *(_BYTE *)(v10 + 10) )
    {
      *(_OWORD *)**(_QWORD **)(v10 + 32) = *(_OWORD *)luaH_getint(*(_QWORD *)(*(_QWORD *)(a1 + 24) + 64LL), 2);
      v11 = *(__int64 **)(v10 + 32);
      v14 = *v11;
      v12 = v11 + 2;
      v13 = (_QWORD *)v14;
      if ( (*(_BYTE *)(v14 + 8) & 0x40) != 0 && v13 == v12 )
        luaC_upvalbarrier_(a1);
    }
  }
  return v8;
}
