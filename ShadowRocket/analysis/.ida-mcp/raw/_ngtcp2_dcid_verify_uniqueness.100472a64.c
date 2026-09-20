// _ngtcp2_dcid_verify_uniqueness @ 0x100472a64
__int64 __fastcall ngtcp2_dcid_verify_uniqueness(__int64 a1, __int64 a2, __int64 *a3, __int64 a4)
{
  size_t v5; // x8
  __int64 v6; // x9
  __int64 v8; // x21

  v5 = *(_QWORD *)(a1 + 8);
  v6 = *a3;
  if ( *(_QWORD *)a1 != a2 )
  {
    if ( v5 != v6 || memcmp((const void *)(a1 + 16), a3 + 1, v5) )
      return 0;
    return 4294967093LL;
  }
  if ( v5 != v6 || memcmp((const void *)(a1 + 16), a3 + 1, v5) )
    return 4294967093LL;
  v8 = 4294967093LL;
  if ( (*(_BYTE *)(a1 + 176) & 2) != 0 )
  {
    if ( (unsigned int)ngtcp2_stateless_reset_token_eq(a1 + 177, a4) )
      return 0;
    else
      return 4294967093LL;
  }
  return v8;
}
