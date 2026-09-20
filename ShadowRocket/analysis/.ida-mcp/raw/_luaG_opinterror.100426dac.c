// _luaG_opinterror @ 0x100426dac
__int64 __fastcall luaG_opinterror(__int64 a1, __int64 a2, __int64 a3, const char *a4)
{
  __int64 v8; // x0
  __int64 v10; // [xsp+8h] [xbp-28h] BYREF

  if ( *(_DWORD *)(a2 + 8) == 3 )
  {
    v10 = *(_QWORD *)a2;
  }
  else if ( !(unsigned int)luaV_tonumber_(a2, &v10) )
  {
    a3 = a2;
  }
  v8 = luaG_typeerror(a1, a3, a4);
  return luaG_tointerror(v8);
}
