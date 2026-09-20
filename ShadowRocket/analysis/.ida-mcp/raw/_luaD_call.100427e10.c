// _luaD_call @ 0x100427e10
__int64 __fastcall luaD_call(__int64 a1, char *a2, __int16 a3, int a4)
{
  unsigned __int16 v6; // w8
  __int64 result; // x0
  __int64 v8; // x0

  v6 = *(_WORD *)(a1 + 198) + 1;
  *(_WORD *)(a1 + 198) = v6;
  if ( v6 < 0xC8u )
    goto LABEL_4;
  if ( v6 == 200 )
  {
    luaG_runerror(a1, "C stack overflow");
  }
  else if ( v6 < 0xE1u )
  {
LABEL_4:
    if ( !a4 )
      ++*(_WORD *)(a1 + 196);
    result = luaD_precall(a1, a2, a3);
    if ( (_DWORD)result )
    {
      if ( a4 )
      {
LABEL_8:
        --*(_WORD *)(a1 + 198);
        return result;
      }
    }
    else
    {
      result = luaV_execute(a1);
      if ( a4 )
        goto LABEL_8;
    }
    --*(_WORD *)(a1 + 196);
    goto LABEL_8;
  }
  v8 = luaD_throw(a1, 6);
  return lua_resume(v8);
}
