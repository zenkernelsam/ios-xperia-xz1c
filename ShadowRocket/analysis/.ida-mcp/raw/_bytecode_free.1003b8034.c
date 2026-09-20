// _bytecode_free @ 0x1003b8034
void __fastcall bytecode_free(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x20

  if ( a1 )
  {
    jv_mem_free(*(void **)a1);
    jv_free(*(_QWORD *)(a1 + 24), *(_QWORD *)(a1 + 32));
    if ( *(int *)(a1 + 56) >= 1 )
    {
      v2 = 0;
      do
        bytecode_free(*(_QWORD *)(*(_QWORD *)(a1 + 48) + 8 * v2++));
      while ( v2 < *(int *)(a1 + 56) );
    }
    if ( !*(_QWORD *)(a1 + 64) )
    {
      v3 = *(_QWORD *)(a1 + 40);
      jv_mem_free(*(void **)v3);
      jv_free(*(_QWORD *)(v3 + 16), *(_QWORD *)(v3 + 24));
      jv_mem_free((void *)v3);
    }
    jv_mem_free(*(void **)(a1 + 48));
    jv_free(*(_QWORD *)(a1 + 72), *(_QWORD *)(a1 + 80));
    jv_mem_free((void *)a1);
  }
}
