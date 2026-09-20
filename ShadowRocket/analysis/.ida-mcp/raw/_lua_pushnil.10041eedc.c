// _lua_pushnil @ 0x10041eedc
__int64 __fastcall lua_pushnil(__int64 result)
{
  __int64 v1; // x8

  v1 = *(_QWORD *)(result + 16);
  *(_DWORD *)(v1 + 8) = 0;
  *(_QWORD *)(result + 16) = v1 + 16;
  return result;
}
