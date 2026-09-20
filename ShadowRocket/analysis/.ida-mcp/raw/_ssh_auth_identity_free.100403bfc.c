// _ssh_auth_identity_free @ 0x100403bfc
void __fastcall ssh_auth_identity_free(int **a1)
{
  if ( a1 )
  {
    ssh_private_key_free(*a1);
    free(a1);
  }
}
