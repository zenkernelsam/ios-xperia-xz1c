// _luaX_setinput @ 0x10042c478
__int64 __fastcall luaX_setinput(__int64 a1, __int64 a2, __int64 a3, __int64 a4, int a5)
{
  __int64 result; // x0
  __int64 *v7; // x8

  *(_DWORD *)(a2 + 16) = 0;
  *(_BYTE *)(a2 + 112) = 46;
  *(_DWORD *)a2 = a5;
  *(_DWORD *)(a2 + 32) = 289;
  *(_QWORD *)(a2 + 56) = a1;
  *(_QWORD *)(a2 + 64) = a3;
  *(_QWORD *)(a2 + 48) = 0;
  *(_QWORD *)(a2 + 4) = 0x100000001LL;
  *(_QWORD *)(a2 + 96) = a4;
  *(_QWORD *)(a2 + 104) = luaS_newlstr(a1, "_ENV", 4u);
  result = luaM_realloc_(*(_QWORD *)(a2 + 56), **(_QWORD **)(a2 + 72), *(_QWORD *)(*(_QWORD *)(a2 + 72) + 16LL), 32);
  v7 = *(__int64 **)(a2 + 72);
  *v7 = result;
  v7[2] = 32;
  return result;
}
