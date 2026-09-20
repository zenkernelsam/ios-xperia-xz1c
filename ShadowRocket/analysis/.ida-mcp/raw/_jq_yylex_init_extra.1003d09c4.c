// _jq_yylex_init_extra @ 0x1003d09c4
__int64 __fastcall jq_yylex_init_extra(int a1, __int64 *a2)
{
  _OWORD *v4; // x0
  _OWORD *v5; // x8
  __int64 v7; // x8
  int *v8; // x0
  int v9; // w8

  if ( a2 )
  {
    v4 = jv_mem_alloc(0xA0u);
    *a2 = (__int64)v4;
    if ( v4 )
    {
      v5 = v4;
      v5[8] = 0u;
      v5[9] = 0u;
      v5[6] = 0u;
      v5[7] = 0u;
      v5[4] = 0u;
      v5[5] = 0u;
      v5[2] = 0u;
      v5[3] = 0u;
      *v5 = 0u;
      v5[1] = 0u;
      v7 = *a2;
      *(_DWORD *)v7 = a1;
      *(_DWORD *)(v7 + 84) = 0;
      *(_DWORD *)(v7 + 88) = 0;
      *(_QWORD *)(v7 + 96) = 0;
      *(_OWORD *)(v7 + 8) = 0u;
      *(_OWORD *)(v7 + 24) = 0u;
      *(_QWORD *)(v7 + 40) = 0;
      *(_QWORD *)(v7 + 64) = 0;
      *(_QWORD *)(v7 + 72) = 0;
      return 0;
    }
    v8 = __error();
    v9 = 12;
  }
  else
  {
    v8 = __error();
    v9 = 22;
  }
  *v8 = v9;
  return 1;
}
