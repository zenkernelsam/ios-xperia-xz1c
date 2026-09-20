// _ssh_ecdsa_key_free @ 0x1004013d4
void __fastcall ssh_ecdsa_key_free(__int64 *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
      sub_10026B530(v2);
    free(a1);
  }
}
