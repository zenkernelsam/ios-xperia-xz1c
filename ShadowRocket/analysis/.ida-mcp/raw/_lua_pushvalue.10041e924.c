// _lua_pushvalue @ 0x10041e924
__n128 __fastcall lua_pushvalue(__int64 a1, __int64 a2)
{
  __n128 *v3; // x20
  __n128 *v4; // x0
  __n128 result; // q0

  v3 = *(__n128 **)(a1 + 16);
  v4 = (__n128 *)sub_10041E7F8(a1, a2);
  result = *v4;
  *v3 = *v4;
  *(_QWORD *)(a1 + 16) += 16LL;
  return result;
}
