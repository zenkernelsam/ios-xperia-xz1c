// _ssh_rsa_free @ 0x1003ff254
void __fastcall ssh_rsa_free(_QWORD *a1)
{
  if ( a1 )
  {
    if ( *a1 )
      sub_100275D70();
    free(a1);
  }
}
