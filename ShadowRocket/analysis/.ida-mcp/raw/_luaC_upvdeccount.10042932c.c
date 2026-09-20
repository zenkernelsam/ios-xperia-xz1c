// _luaC_upvdeccount @ 0x10042932c
__int64 __fastcall luaC_upvdeccount(__int64 result, _QWORD *a2)
{
  __int64 v2; // x8

  v2 = a2[1] - 1LL;
  a2[1] = v2;
  if ( !v2 && (_QWORD *)*a2 == a2 + 2 )
    return luaM_realloc_(result, a2, 32, 0);
  return result;
}
