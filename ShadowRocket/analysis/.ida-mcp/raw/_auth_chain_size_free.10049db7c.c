// _auth_chain_size_free @ 0x10049db7c
void __fastcall auth_chain_size_free(_QWORD *a1)
{
  void *v2; // x0

  if ( a1 )
  {
    v2 = (void *)a1[1];
    if ( v2 )
      free(v2);
    free(a1);
  }
}
