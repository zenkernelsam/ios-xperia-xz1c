// _luaF_newproto @ 0x100428fc0
double __fastcall luaF_newproto(__int64 a1)
{
  __int64 v1; // x0

  v1 = luaC_newobj(a1, 9, 120);
  *(_WORD *)(v1 + 10) = 0;
  *(_BYTE *)(v1 + 12) = 0;
  *(_OWORD *)(v1 + 16) = 0u;
  *(_OWORD *)(v1 + 32) = 0u;
  *(_OWORD *)(v1 + 48) = 0u;
  *(_OWORD *)(v1 + 64) = 0u;
  *(_OWORD *)(v1 + 80) = 0u;
  *(_OWORD *)(v1 + 96) = 0u;
  return 0.0;
}
