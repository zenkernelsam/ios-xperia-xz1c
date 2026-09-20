// _ngtcp2_pv_next_expiry @ 0x100491988
__int64 __fastcall ngtcp2_pv_next_expiry(__int64 a1)
{
  __int64 v1; // x8

  if ( (*(_BYTE *)(a1 + 696) & 2) != 0 )
    return -1;
  v1 = *(_QWORD *)(a1 + 456);
  if ( !v1 )
    return -1;
  else
    return *(_QWORD *)ngtcp2_ringbuf_get(a1 + 416, v1 - 1);
}
