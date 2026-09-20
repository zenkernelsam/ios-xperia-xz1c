// _ngtcp2_pv_validation_timed_out @ 0x10049191c
bool __fastcall ngtcp2_pv_validation_timed_out(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v3; // x8
  unsigned __int64 *v5; // x0
  unsigned __int64 v6; // x8

  if ( a1[84] == -1 )
    return 0;
  v3 = a1[57];
  if ( !v3 )
    sub_10052B638();
  v5 = (unsigned __int64 *)ngtcp2_ringbuf_get(a1 + 52, v3 - 1);
  v6 = a1[82] + a1[84];
  if ( v6 <= *v5 )
    v6 = *v5;
  return v6 <= a2;
}
