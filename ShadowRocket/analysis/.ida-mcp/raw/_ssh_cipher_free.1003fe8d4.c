// _ssh_cipher_free @ 0x1003fe8d4
void __fastcall ssh_cipher_free(__int64 *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
      sub_100266054(v2);
    free(a1);
  }
}
