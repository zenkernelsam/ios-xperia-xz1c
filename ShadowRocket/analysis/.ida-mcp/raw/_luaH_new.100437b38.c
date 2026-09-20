// _luaH_new @ 0x100437b38
__int64 __fastcall luaH_new(__int64 a1)
{
  __int64 result; // x0

  result = luaC_newobj(a1, 5, 56);
  *(_WORD *)(result + 10) = 255;
  *(_DWORD *)(result + 12) = 0;
  *(_QWORD *)(result + 16) = 0;
  *(_QWORD *)(result + 24) = &unk_1006648F0;
  *(_QWORD *)(result + 32) = &unk_1006648F0;
  *(_QWORD *)(result + 40) = 0;
  return result;
}
