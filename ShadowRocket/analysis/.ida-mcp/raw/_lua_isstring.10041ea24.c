// _lua_isstring @ 0x10041ea24
bool __fastcall lua_isstring(__int64 a1, __int64 a2)
{
  return (*(_DWORD *)(sub_10041E7F8(a1, a2) + 8) & 0xFu) - 3 < 2;
}
