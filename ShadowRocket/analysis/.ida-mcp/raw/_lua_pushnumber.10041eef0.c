// _lua_pushnumber @ 0x10041eef0
__int64 __fastcall lua_pushnumber(__int64 result, double a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 16);
  *(double *)v2 = a2;
  *(_DWORD *)(v2 + 8) = 3;
  *(_QWORD *)(result + 16) += 16LL;
  return result;
}
