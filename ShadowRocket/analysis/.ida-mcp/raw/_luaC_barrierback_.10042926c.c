// _luaC_barrierback_ @ 0x10042926c
__int64 __fastcall luaC_barrierback_(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 24);
  *(_BYTE *)(a2 + 9) &= ~4u;
  *(_QWORD *)(a2 + 48) = *(_QWORD *)(v2 + 120);
  *(_QWORD *)(v2 + 120) = a2;
  return result;
}
