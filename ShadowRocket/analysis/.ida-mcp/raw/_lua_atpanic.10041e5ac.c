// _lua_atpanic @ 0x10041e5ac
__int64 __fastcall lua_atpanic(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  __int64 result; // x0

  v2 = *(_QWORD *)(a1 + 24);
  result = *(_QWORD *)(v2 + 216);
  *(_QWORD *)(v2 + 216) = a2;
  return result;
}
