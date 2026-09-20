// _luaC_step @ 0x100429b98
__int64 __fastcall luaC_step(__int64 a1)
{
  __int64 v1; // x19
  __int64 v3; // x8
  __int64 v4; // x9
  __int64 v5; // x11
  __int64 v6; // x9
  __int64 v7; // x21
  int v8; // w8
  __int64 v9; // x0
  __int64 v10; // x1
  unsigned __int64 v11; // x8
  signed __int64 v12; // x9
  signed __int64 v13; // x11
  __int64 v14; // x8

  v1 = *(_QWORD *)(a1 + 24);
  if ( *(_BYTE *)(v1 + 87) )
  {
    v3 = *(_QWORD *)(v1 + 24) / 200LL + 1;
    v4 = *(int *)(v1 + 208);
    v5 = 0x7FFFFFFFFFFFFFFFLL / v4;
    v6 = v3 * v4;
    if ( v3 >= v5 )
      v7 = 0x7FFFFFFFFFFFFFFFLL;
    else
      v7 = v6;
    while ( 1 )
    {
      v7 -= sub_1004296F4(a1);
      v8 = *(unsigned __int8 *)(v1 + 85);
      if ( v7 < -2399 )
        break;
      if ( v8 == 7 )
        goto LABEL_10;
    }
    if ( v8 != 7 )
    {
      luaE_setdebt(v1, 200 * (v7 / *(int *)(v1 + 208)));
      return sub_100429CB4(a1);
    }
LABEL_10:
    v11 = *(_QWORD *)(v1 + 40) / 0x64uLL;
    v12 = *(int *)(v1 + 204);
    v13 = 0x7FFFFFFFFFFFFFFFLL / v11;
    v14 = v11 * v12;
    if ( v13 <= v12 )
      v14 = 0x7FFFFFFFFFFFFFFFLL;
    v10 = *(_QWORD *)(v1 + 24) + *(_QWORD *)(v1 + 16) - v14;
    v9 = v1;
  }
  else
  {
    v9 = *(_QWORD *)(a1 + 24);
    v10 = -24000;
  }
  return luaE_setdebt(v9, v10);
}
