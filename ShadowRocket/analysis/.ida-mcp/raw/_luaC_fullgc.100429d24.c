// _luaC_fullgc @ 0x100429d24
__int64 __fastcall luaC_fullgc(__int64 a1, int a2)
{
  __int64 v3; // x19
  __int64 v4; // x0
  unsigned __int64 v5; // x8
  signed __int64 v6; // x9
  signed __int64 v7; // x11
  __int64 v8; // x8

  v3 = *(_QWORD *)(a1 + 24);
  if ( a2 )
    *(_BYTE *)(v3 + 86) = 1;
  if ( *(unsigned __int8 *)(v3 + 85) <= 1u )
  {
    *(_BYTE *)(v3 + 85) = 2;
    do
      v4 = sub_1004294F0(a1);
    while ( v4 == v3 + 88 );
    *(_QWORD *)(v3 + 96) = v4;
  }
  luaC_runtilstate(a1, 0x80u);
  luaC_runtilstate(a1, 0xFFFFFF7F);
  luaC_runtilstate(a1, 0x40u);
  luaC_runtilstate(a1, 0x80u);
  *(_BYTE *)(v3 + 86) = 0;
  v5 = *(_QWORD *)(v3 + 40) / 0x64uLL;
  v6 = *(int *)(v3 + 204);
  v7 = 0x7FFFFFFFFFFFFFFFLL / v5;
  v8 = v5 * v6;
  if ( v7 <= v6 )
    v8 = 0x7FFFFFFFFFFFFFFFLL;
  return luaE_setdebt(v3, *(_QWORD *)(v3 + 24) + *(_QWORD *)(v3 + 16) - v8);
}
