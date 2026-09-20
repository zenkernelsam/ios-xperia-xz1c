// _luaX_init @ 0x10042c248
__int64 __fastcall luaX_init(__int64 a1)
{
  __int64 v2; // x0
  char **v3; // x21
  __int64 i; // x22
  char *v5; // t1
  __int64 v6; // x20
  __int64 result; // x0

  v2 = luaS_newlstr(a1, "_ENV", 4u);
  luaC_fix(a1, v2);
  v3 = off_100731DF0;
  for ( i = 1; i != 23; ++i )
  {
    v5 = *v3++;
    v6 = luaS_new(a1, v5);
    result = luaC_fix(a1, v6);
    *(_BYTE *)(v6 + 10) = i;
  }
  return result;
}
