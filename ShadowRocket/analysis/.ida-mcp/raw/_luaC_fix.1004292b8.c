// _luaC_fix @ 0x1004292b8
__int64 __fastcall luaC_fix(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 24);
  *(_BYTE *)(a2 + 9) &= 0xFCu;
  *(_QWORD *)(v2 + 88) = *(_QWORD *)a2;
  *(_QWORD *)a2 = *(_QWORD *)(v2 + 160);
  *(_QWORD *)(v2 + 160) = a2;
  return result;
}
