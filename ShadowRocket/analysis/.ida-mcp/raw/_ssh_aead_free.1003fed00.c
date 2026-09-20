// _ssh_aead_free @ 0x1003fed00
void __fastcall ssh_aead_free(char *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = *(_QWORD *)a1;
    if ( v2 )
      sub_100266054(v2);
    *(_OWORD *)(a1 + 40) = 0u;
    *(_OWORD *)(a1 + 24) = 0u;
    free(a1);
  }
}
