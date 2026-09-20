// _luaH_free @ 0x100437b70
__int64 __fastcall luaH_free(__int64 a1, __int64 a2)
{
  void *v4; // x1

  v4 = *(void **)(a2 + 24);
  if ( v4 != &unk_1006648F0 )
    luaM_realloc_(a1, (__int64)v4, 32LL * (1 << *(_BYTE *)(a2 + 11)), 0);
  luaM_realloc_(a1, *(_QWORD *)(a2 + 16), 16LL * *(unsigned int *)(a2 + 12), 0);
  return luaM_realloc_(a1, a2, 56, 0);
}
