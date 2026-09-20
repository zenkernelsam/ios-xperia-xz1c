// _jq_parse @ 0x1003d4984
__int64 __fastcall jq_parse(__int64 a1, __int64 *a2)
{
  void **v4; // x21
  __int64 v5; // x1
  __int64 v6; // x4
  __int64 v7; // x5
  __int64 v8; // x6
  __int64 v9; // x7
  __n128 v10; // q0
  __int64 v11; // x20
  __int64 v12; // x1
  int v14; // [xsp+4h] [xbp-2Ch] BYREF
  __int64 v15; // [xsp+8h] [xbp-28h] BYREF

  jq_yylex_init_extra(0, &v15);
  v4 = (void **)jq_yy_scan_bytes(*(char **)(a1 + 16), *(_DWORD *)(a1 + 24), v15);
  v14 = 0;
  *a2 = gen_noop();
  a2[1] = v5;
  yyparse(a2, &v14, a1, &v15, v6, v7, v8, v9, v10);
  jq_yy_delete_buffer(v4, v15);
  jq_yylex_destroy(v15);
  v11 = (unsigned int)v14;
  if ( v14 >= 1 )
  {
    block_free((_QWORD *)*a2);
    *a2 = gen_noop();
    a2[1] = v12;
  }
  return v11;
}
