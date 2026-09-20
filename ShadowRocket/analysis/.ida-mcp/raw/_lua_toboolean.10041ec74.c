// _lua_toboolean @ 0x10041ec74
__int64 __fastcall lua_toboolean(__int64 a1, __int64 a2)
{
  _DWORD *v2; // x8
  __int64 result; // x0

  v2 = (_DWORD *)sub_10041E7F8(a1, a2);
  result = (unsigned int)v2[2];
  if ( (_DWORD)result )
    return (_DWORD)result != 1 || *v2 != 0;
  return result;
}
