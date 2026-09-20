// _luaS_new @ 0x100434280
__int64 __fastcall luaS_new(__int64 a1, char *__s1)
{
  unsigned int v4; // w22
  __int64 v5; // x23
  __int64 v6; // x21
  size_t v7; // x0

  v4 = (unsigned int)__s1 % 0x7F;
  v5 = *(_QWORD *)(a1 + 24) + 512LL;
  v6 = *(_QWORD *)(v5 + 8LL * ((unsigned int)__s1 % 0x7F));
  if ( strcmp(__s1, (const char *)(v6 + 24)) )
  {
    v7 = strlen(__s1);
    v6 = luaS_newlstr(a1, __s1, v7);
    *(_QWORD *)(v5 + 8LL * v4) = v6;
  }
  return v6;
}
