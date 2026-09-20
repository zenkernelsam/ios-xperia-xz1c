// _ngtcp2_dcidtr_check_path_retired @ 0x100487414
__int64 __fastcall ngtcp2_dcidtr_check_path_retired(__int64 a1)
{
  __int64 v1; // x22
  __int64 v3; // x21
  __int64 v4; // x0

  v1 = *(_QWORD *)(a1 + 2536);
  if ( !v1 )
    return 0;
  v3 = 0;
  while ( 1 )
  {
    v4 = ngtcp2_ringbuf_get(a1 + 2496, v3);
    if ( (unsigned int)ngtcp2_path_eq(v4 + 40) )
      break;
    if ( v1 == ++v3 )
      return 0;
  }
  return 1;
}
