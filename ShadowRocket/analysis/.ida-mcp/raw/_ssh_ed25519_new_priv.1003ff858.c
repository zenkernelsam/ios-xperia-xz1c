// _ssh_ed25519_new_priv @ 0x1003ff858
__int64 *__fastcall ssh_ed25519_new_priv(__int64 a1, __int64 a2)
{
  __int64 *v3; // x0
  __int64 *v4; // x19
  __int64 v5; // x0

  if ( !a1 || a2 != 64 && a2 != 32 )
    return 0;
  v3 = (__int64 *)calloc(1u, 0x10u);
  v4 = v3;
  if ( v3 )
  {
    *((_DWORD *)v3 + 2) = 1;
    v5 = sub_1002CA870(949, 0, a1, 32);
    *v4 = v5;
    if ( !v5 )
    {
      free(v4);
      return 0;
    }
  }
  return v4;
}
