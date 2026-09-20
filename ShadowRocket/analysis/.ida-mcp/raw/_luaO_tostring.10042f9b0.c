// _luaO_tostring @ 0x10042f9b0
__int64 __fastcall luaO_tostring(int a1, double *a2)
{
  size_t v4; // x21
  lconv *v5; // x0
  char *v6; // x9
  __int64 result; // x0
  char __s[50]; // [xsp+16h] [xbp-5Ah] BYREF

  if ( *((_DWORD *)a2 + 2) == 19 )
  {
    v4 = __sprintf_chk(__s, 0, 0x32u, "%lld", *(_QWORD *)a2);
  }
  else
  {
    v4 = __sprintf_chk(__s, 0, 0x32u, "%.14g", *a2);
    if ( !__s[strspn(__s, "-0123456789")] )
    {
      v5 = localeconv();
      v6 = &__s[v4];
      *v6 = *v5->decimal_point;
      v4 += 2LL;
      v6[1] = 48;
    }
  }
  result = luaS_newlstr(a1, __s, v4);
  *(_QWORD *)a2 = result;
  *((_DWORD *)a2 + 2) = *(unsigned __int8 *)(result + 8) | 0x40;
  return result;
}
