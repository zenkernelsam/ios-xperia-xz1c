// _ssh_private_key_free @ 0x100400e0c
void __fastcall ssh_private_key_free(int *a1)
{
  int v2; // w8
  __int64 *v3; // x0
  _QWORD *v4; // x0
  __int64 *v5; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( (unsigned int)(*a1 - 1) >= 3 )
    {
      if ( v2 == 4 )
      {
        v5 = (__int64 *)*((_QWORD *)a1 + 1);
        if ( v5 )
          ssh_ed25519_free(v5);
      }
      else if ( !v2 )
      {
        v4 = (_QWORD *)*((_QWORD *)a1 + 1);
        if ( v4 )
          ssh_rsa_free(v4);
      }
    }
    else
    {
      v3 = (__int64 *)*((_QWORD *)a1 + 1);
      if ( v3 )
        ssh_ecdsa_key_free(v3);
    }
    free(a1);
  }
}
