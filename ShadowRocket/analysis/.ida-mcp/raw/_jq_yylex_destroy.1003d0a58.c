// _jq_yylex_destroy @ 0x1003d0a58
__int64 __fastcall jq_yylex_destroy(__int64 a1)
{
  _QWORD *i; // x0

  for ( i = *(_QWORD **)(a1 + 40); i; i = *(_QWORD **)(a1 + 40) )
  {
    if ( !i[*(_QWORD *)(a1 + 24)] )
      break;
    jq_yy_delete_buffer((void **)i[*(_QWORD *)(a1 + 24)], a1);
    *(_QWORD *)(*(_QWORD *)(a1 + 40) + 8LL * *(_QWORD *)(a1 + 24)) = 0;
    jq_yypop_buffer_state(a1);
  }
  jv_mem_free(i);
  *(_QWORD *)(a1 + 40) = 0;
  jv_mem_free(*(void **)(a1 + 96));
  *(_DWORD *)(a1 + 84) = 0;
  *(_DWORD *)(a1 + 88) = 0;
  *(_QWORD *)(a1 + 96) = 0;
  *(_OWORD *)(a1 + 8) = 0u;
  *(_OWORD *)(a1 + 24) = 0u;
  *(_QWORD *)(a1 + 40) = 0;
  *(_QWORD *)(a1 + 64) = 0;
  *(_QWORD *)(a1 + 72) = 0;
  jv_mem_free((void *)a1);
  return 0;
}
