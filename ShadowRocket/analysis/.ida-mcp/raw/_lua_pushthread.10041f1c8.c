// _lua_pushthread @ 0x10041f1c8
bool __fastcall lua_pushthread(__int64 a1)
{
  __int64 v1; // x8
  __int64 v2; // x9

  v1 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v1 = a1;
  *(_DWORD *)(v1 + 8) = 72;
  v2 = *(_QWORD *)(a1 + 24);
  *(_QWORD *)(a1 + 16) += 16LL;
  return *(_QWORD *)(v2 + 224) == a1;
}
