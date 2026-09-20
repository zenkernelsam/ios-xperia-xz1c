// _ngtcp2_dcidtr_find_bound_dcid @ 0x100486a9c
__int64 __fastcall ngtcp2_dcidtr_find_bound_dcid(__int64 a1)
{
  __int64 v1; // x23
  __int64 v3; // x21
  __int64 v4; // x22

  v1 = *(_QWORD *)(a1 + 1688);
  if ( !v1 )
    return 0;
  v3 = 0;
  while ( 1 )
  {
    v4 = ngtcp2_ringbuf_get(a1 + 1648, v3);
    if ( (unsigned int)ngtcp2_path_eq(v4 + 40) )
      break;
    if ( v1 == ++v3 )
      return 0;
  }
  return v4;
}
