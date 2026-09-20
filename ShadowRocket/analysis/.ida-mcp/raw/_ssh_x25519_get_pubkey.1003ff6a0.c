// _ssh_x25519_get_pubkey @ 0x1003ff6a0
__n128 __fastcall ssh_x25519_get_pubkey(__int64 a1, __int64 a2)
{
  __n128 result; // q0
  __int128 v3; // q1

  if ( a1 )
  {
    if ( a2 )
    {
      result = *(__n128 *)(a1 + 8);
      v3 = *(_OWORD *)(a1 + 24);
      *(__n128 *)a2 = result;
      *(_OWORD *)(a2 + 16) = v3;
    }
  }
  return result;
}
