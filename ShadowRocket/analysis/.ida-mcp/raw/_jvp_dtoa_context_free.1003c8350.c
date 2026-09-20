// _jvp_dtoa_context_free @ 0x1003c8350
_QWORD *__fastcall jvp_dtoa_context_free(__int64 a1)
{
  int *i; // x0
  __int64 v3; // x8
  __int64 j; // x20
  _QWORD *result; // x0

  for ( i = *(int **)(a1 + 64); i; i = *(int **)(a1 + 64) )
  {
    *(_QWORD *)(a1 + 64) = *(_QWORD *)i;
    v3 = i[2];
    if ( (int)v3 < 8 )
    {
      *(_QWORD *)i = *(_QWORD *)(a1 + 8 * v3);
      *(_QWORD *)(a1 + 8 * v3) = i;
    }
    else
    {
      jv_mem_free(i);
    }
  }
  for ( j = 0; j != 8; ++j )
  {
    while ( 1 )
    {
      result = *(_QWORD **)(a1 + 8 * j);
      if ( !result )
        break;
      *(_QWORD *)(a1 + 8 * j) = *result;
      jv_mem_free(result);
    }
  }
  return result;
}
