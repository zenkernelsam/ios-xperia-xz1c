// _jq_yy_delete_buffer @ 0x1003d0728
void __fastcall jq_yy_delete_buffer(void **a1, __int64 a2)
{
  __int64 v3; // x8
  void **v4; // x9

  if ( a1 )
  {
    v3 = *(_QWORD *)(a2 + 40);
    if ( v3 )
      v4 = *(void ***)(v3 + 8LL * *(_QWORD *)(a2 + 24));
    else
      v4 = 0;
    if ( v4 == a1 )
      *(_QWORD *)(v3 + 8LL * *(_QWORD *)(a2 + 24)) = 0;
    if ( *((_DWORD *)a1 + 8) )
      jv_mem_free(a1[1]);
    jv_mem_free(a1);
  }
}
