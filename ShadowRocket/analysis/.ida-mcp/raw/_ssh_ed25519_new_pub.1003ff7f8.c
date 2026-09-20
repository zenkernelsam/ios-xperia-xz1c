// _ssh_ed25519_new_pub @ 0x1003ff7f8
_QWORD *__fastcall ssh_ed25519_new_pub(__int64 a1)
{
  _QWORD *v2; // x19
  __int64 v3; // x0

  if ( !a1 )
    return 0;
  v2 = calloc(1u, 0x10u);
  if ( v2 )
  {
    v3 = sub_1002CA914(949, 0, a1, 32);
    *v2 = v3;
    if ( !v3 )
    {
      free(v2);
      return 0;
    }
  }
  return v2;
}
