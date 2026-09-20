// _ssh_auth_identity_new_from_pem @ 0x100403b88
_QWORD *__fastcall ssh_auth_identity_new_from_pem(const void *a1, size_t a2, const char *a3)
{
  _QWORD *v3; // x19
  char *v7; // x0

  v3 = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      v3 = calloc(1u, 8u);
      if ( v3 )
      {
        v7 = ssh_private_key_parse(a1, a2, a3);
        *v3 = v7;
        if ( !v7 )
        {
          free(v3);
          return 0;
        }
      }
    }
  }
  return v3;
}
