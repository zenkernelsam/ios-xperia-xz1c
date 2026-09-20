// _ngtcp2_dcidtr_pop_bound_dcid @ 0x1004870c4
__int64 __fastcall ngtcp2_dcidtr_pop_bound_dcid(__int64 a1, __int64 a2)
{
  __int64 v2; // x24
  __int64 v5; // x21
  __int64 v6; // x23
  __n128 v8; // q0

  v2 = *(_QWORD *)(a1 + 1688);
  if ( !v2 )
    return 4294967095LL;
  v5 = 0;
  while ( 1 )
  {
    v6 = ngtcp2_ringbuf_get(a1 + 1648, v5);
    if ( (unsigned int)ngtcp2_path_eq(v6 + 40) )
      break;
    if ( v2 == ++v5 )
      return 4294967095LL;
  }
  v8 = ngtcp2_dcid_copy(a2, v6);
  sub_100487154(a1 + 1648, v5, v8);
  return 0;
}
