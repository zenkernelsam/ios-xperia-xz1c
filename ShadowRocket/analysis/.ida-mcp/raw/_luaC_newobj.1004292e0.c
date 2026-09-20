// _luaC_newobj @ 0x1004292e0
__int64 __fastcall luaC_newobj(__int64 a1, char a2, __int64 a3)
{
  __int64 v4; // x20
  __int64 result; // x0

  v4 = *(_QWORD *)(a1 + 24);
  result = luaM_realloc_(a1, 0, a2 & 0xF, a3);
  *(_BYTE *)(result + 9) = *(_BYTE *)(v4 + 84) & 3;
  *(_BYTE *)(result + 8) = a2;
  *(_QWORD *)result = *(_QWORD *)(v4 + 88);
  *(_QWORD *)(v4 + 88) = result;
  return result;
}
