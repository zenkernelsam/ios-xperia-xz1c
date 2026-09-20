// _luaF_freeproto @ 0x100428ff4
__int64 __fastcall luaF_freeproto(__int64 a1, __int64 a2)
{
  luaM_realloc_(a1, *(_QWORD *)(a2 + 56), 4LL * *(int *)(a2 + 24), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 64), 8LL * *(int *)(a2 + 32), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 48), 16LL * *(int *)(a2 + 20), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 72), 4LL * *(int *)(a2 + 28), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 80), 16LL * *(int *)(a2 + 36), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 88), 16LL * *(int *)(a2 + 16), 0);
  return luaM_realloc_(a1, a2, 120, 0);
}
