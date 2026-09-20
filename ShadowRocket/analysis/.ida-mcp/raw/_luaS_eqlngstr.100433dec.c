// _luaS_eqlngstr @ 0x100433dec
bool __fastcall luaS_eqlngstr(__int64 a1, __int64 a2)
{
  size_t v2; // x2

  if ( a1 == a2 )
    return 1;
  v2 = *(_QWORD *)(a1 + 16);
  return v2 == *(_QWORD *)(a2 + 16) && memcmp((const void *)(a1 + 24), (const void *)(a2 + 24), v2) == 0;
}
