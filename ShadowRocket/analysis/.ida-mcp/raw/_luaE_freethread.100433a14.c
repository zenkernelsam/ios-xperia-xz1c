// _luaE_freethread @ 0x100433a14
__int64 __fastcall luaE_freethread(__int64 a1, __int64 a2)
{
  __int64 v4; // x21

  v4 = a2 - 8;
  luaF_close(a2, *(_QWORD *)(a2 + 56));
  sub_100433A64(a2);
  return luaM_realloc_(a1, v4, 216, 0);
}
