// _lua_iscfunction @ 0x10041e9a4
bool __fastcall lua_iscfunction(__int64 a1, __int64 a2)
{
  int v2; // w8

  v2 = *(_DWORD *)(sub_10041E7F8(a1, a2) + 8);
  return v2 == 22 || v2 == 102;
}
