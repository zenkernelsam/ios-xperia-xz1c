// _lua_upvaluejoin @ 0x1004202a4
__int64 __fastcall lua_upvaluejoin(__int64 a1, __int64 a2, int a3, __int64 a4, int a5)
{
  __int64 v9; // x23
  __int64 v10; // x22
  __int64 v11; // x20
  __int64 result; // x0
  __int64 *v13; // x1
  __int64 v14; // x8

  v9 = *(_QWORD *)sub_10041E7F8(a1, a2) + 32LL;
  v10 = a3 - 1LL;
  v11 = *(_QWORD *)sub_10041E7F8(a1, a4) + 8LL * a5;
  result = luaC_upvdeccount(a1, *(_QWORD *)(v9 + 8 * v10));
  v13 = *(__int64 **)(v11 + 24);
  *(_QWORD *)(v9 + 8 * v10) = v13;
  v14 = *v13;
  ++v13[1];
  if ( (__int64 *)v14 != v13 + 2 )
  {
    *((_DWORD *)v13 + 6) = 1;
    v13 = *(__int64 **)(v9 + 8 * v10);
    v14 = *v13;
  }
  if ( (*(_BYTE *)(v14 + 8) & 0x40) != 0 && (__int64 *)v14 == v13 + 2 )
    return luaC_upvalbarrier_(a1);
  return result;
}
