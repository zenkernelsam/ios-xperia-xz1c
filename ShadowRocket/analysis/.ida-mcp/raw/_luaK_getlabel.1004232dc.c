// _luaK_getlabel @ 0x1004232dc
__int64 __fastcall luaK_getlabel(__int64 a1)
{
  __int64 v1; // x8

  v1 = *(unsigned int *)(a1 + 32);
  *(_DWORD *)(a1 + 36) = v1;
  return v1;
}
