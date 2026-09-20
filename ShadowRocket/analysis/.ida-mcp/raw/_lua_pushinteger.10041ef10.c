// _lua_pushinteger @ 0x10041ef10
__int64 __fastcall lua_pushinteger(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 16);
  *(_QWORD *)v2 = a2;
  *(_DWORD *)(v2 + 8) = 19;
  *(_QWORD *)(result + 16) += 16LL;
  return result;
}
