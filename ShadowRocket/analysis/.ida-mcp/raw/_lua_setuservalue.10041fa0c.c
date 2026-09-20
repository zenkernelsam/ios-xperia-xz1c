// _lua_setuservalue @ 0x10041fa0c
__int64 __fastcall lua_setuservalue(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x8

  result = sub_10041E7F8(a1, a2);
  v4 = *(_QWORD *)(a1 + 16);
  v5 = *(_QWORD *)result;
  *(_QWORD *)(v5 + 32) = *(_QWORD *)(v4 - 16);
  *(_BYTE *)(v5 + 10) = *(_DWORD *)(v4 - 8);
  v6 = *(_QWORD *)(a1 + 16);
  if ( (*(_BYTE *)(v6 - 8) & 0x40) != 0
    && (*(_BYTE *)(*(_QWORD *)result + 9LL) & 4) != 0
    && (*(_BYTE *)(*(_QWORD *)(v6 - 16) + 9LL) & 3) != 0 )
  {
    result = luaC_barrier_(a1);
    v6 = *(_QWORD *)(a1 + 16);
  }
  *(_QWORD *)(a1 + 16) = v6 - 16;
  return result;
}
