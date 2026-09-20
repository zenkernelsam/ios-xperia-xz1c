// _auth_chain_get_rand_len @ 0x10049f0fc
__int64 __fastcall auth_chain_get_rand_len(__int64 a1, __int64 a2, int a3, int a4)
{
  __int64 v4; // x8
  __int64 v5; // x9
  unsigned int v6; // w10

  v4 = 104;
  if ( !a4 )
    v4 = 88;
  v5 = 72;
  if ( !a4 )
    v5 = 56;
  v6 = *(unsigned __int8 *)(*(_QWORD *)(a1 + 32) + 11LL);
  if ( v6 > 0x63 )
  {
    if ( v6 - 101 < 2 )
      return auth_chain_e_get_rand_len(a1, a2, a3, (unsigned __int64 *)(a1 + v4), a1 + v5);
    if ( v6 == 100 )
      return auth_chain_d_get_rand_len(a1, a2, a3, (unsigned __int64 *)(a1 + v4), a1 + v5);
    return 0;
  }
  if ( v6 == 97 )
    return auth_chain_a_get_rand_len(a1, a2, a3, (unsigned __int64 *)(a1 + v4), a1 + v5);
  if ( v6 != 98 )
  {
    if ( v6 == 99 )
      return auth_chain_c_get_rand_len(a1, a2, a3, (unsigned __int64 *)(a1 + v4), a1 + v5);
    return 0;
  }
  return auth_chain_b_get_rand_len(a1, a2, a3, (unsigned __int64 *)(a1 + v4), a1 + v5);
}
