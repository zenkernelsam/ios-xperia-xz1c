// _luaF_newLclosure @ 0x100428dc0
__int64 __fastcall luaF_newLclosure(__int64 a1, unsigned int a2)
{
  __int64 v3; // x0
  __int64 v4; // x20

  v3 = luaC_newobj(a1, 6, (int)(8 * a2 + 32));
  v4 = v3;
  *(_QWORD *)(v3 + 24) = 0;
  *(_BYTE *)(v3 + 10) = a2;
  if ( a2 )
    bzero((void *)(v3 - 8LL * (a2 - 1) + 8LL * (int)(a2 - 1) + 32), 8LL * a2);
  return v4;
}
