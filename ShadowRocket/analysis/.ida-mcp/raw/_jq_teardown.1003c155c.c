// _jq_teardown @ 0x1003c155c
void __fastcall jq_teardown(__int64 **a1)
{
  __int64 *v1; // x19

  v1 = *a1;
  if ( *a1 )
  {
    *a1 = 0;
    sub_1003C1474(v1);
    bytecode_free(v1[2]);
    v1[2] = 0;
    jv_free(v1[22], v1[23]);
    jv_mem_free(v1);
  }
}
