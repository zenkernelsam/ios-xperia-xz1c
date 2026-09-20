// _luaE_extendCI @ 0x1004337c8
__int64 __fastcall luaE_extendCI(__int64 a1)
{
  __int64 result; // x0
  __int64 v3; // x8

  result = luaM_realloc_(a1, 0, 0, 72);
  v3 = *(_QWORD *)(a1 + 32);
  *(_QWORD *)(v3 + 24) = result;
  *(_QWORD *)(result + 16) = v3;
  *(_QWORD *)(result + 24) = 0;
  return result;
}
