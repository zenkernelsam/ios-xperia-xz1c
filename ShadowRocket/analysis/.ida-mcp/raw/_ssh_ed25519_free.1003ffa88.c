// _ssh_ed25519_free @ 0x1003ffa88
void __fastcall ssh_ed25519_free(__int64 *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
      sub_1002CA1D0(v2);
    free(a1);
  }
}
