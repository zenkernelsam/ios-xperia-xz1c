// _ssh_x25519_free @ 0x1003ff7b8
void __fastcall ssh_x25519_free(__int64 *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
      sub_1002CA1D0(v2);
    a1[4] = 0;
    *(_OWORD *)a1 = 0u;
    *((_OWORD *)a1 + 1) = 0u;
    free(a1);
  }
}
