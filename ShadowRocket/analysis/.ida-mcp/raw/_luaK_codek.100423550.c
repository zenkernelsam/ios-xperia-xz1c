// _luaK_codek @ 0x100423550
__int64 __fastcall luaK_codek(__int64 a1, int a2, int a3)
{
  int v5; // w8
  __int64 v7; // x21

  v5 = a2 << 6;
  if ( a3 < 0x40000 )
    return sub_100423464(a1, v5 | (a3 << 14) | 1u);
  v7 = sub_100423464(a1, v5 | 2u);
  sub_100423464(a1, (a3 << 6) | 0x2Eu);
  return v7;
}
