// _lua_dump @ 0x10041fd08
__int64 __fastcall lua_dump(__int64 a1)
{
  if ( *(_DWORD *)(*(_QWORD *)(a1 + 16) - 8LL) == 70 )
    return luaU_dump();
  else
    return 1;
}
