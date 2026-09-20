// _lua_pushboolean @ 0x10041f180
__int64 __fastcall lua_pushboolean(__int64 result, int a2)
{
  _DWORD *v2; // x8

  v2 = *(_DWORD **)(result + 16);
  *v2 = a2 != 0;
  v2[2] = 1;
  *(_QWORD *)(result + 16) += 16LL;
  return result;
}
