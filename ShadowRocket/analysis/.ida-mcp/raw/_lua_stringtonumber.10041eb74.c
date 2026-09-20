// _lua_stringtonumber @ 0x10041eb74
__int64 __fastcall lua_stringtonumber(__int64 a1, char *__s1)
{
  __int64 result; // x0

  result = luaO_str2num(__s1);
  if ( result )
    *(_QWORD *)(a1 + 16) += 16LL;
  return result;
}
