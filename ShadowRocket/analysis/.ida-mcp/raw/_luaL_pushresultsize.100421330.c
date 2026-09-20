// _luaL_pushresultsize @ 0x100421330
__int64 __fastcall luaL_pushresultsize(__int64 a1, __int64 a2)
{
  *(_QWORD *)(a1 + 16) += a2;
  return luaL_pushresult(a1);
}
