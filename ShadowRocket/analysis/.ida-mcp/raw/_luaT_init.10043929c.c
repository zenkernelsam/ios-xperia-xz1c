// _luaT_init @ 0x10043929c
__int64 __fastcall luaT_init(__int64 a1)
{
  char **v2; // x20
  __int64 i; // x21
  char *v4; // t1
  __int64 result; // x0

  v2 = off_1007324C0;
  for ( i = 31; i != 55; ++i )
  {
    v4 = *v2++;
    *(_QWORD *)(*(_QWORD *)(a1 + 24) + 8 * i) = luaS_new(a1, v4);
    result = luaC_fix(a1, *(_QWORD *)(*(_QWORD *)(a1 + 24) + 8 * i));
  }
  return result;
}
