// _ngtcp2_pv_handle_entry_expiry @ 0x1004918ac
unsigned __int64 *__fastcall ngtcp2_pv_handle_entry_expiry(unsigned __int64 *result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 *v4; // x19
  unsigned __int64 v5; // x8
  __int64 v6; // x8

  v2 = result[57];
  if ( v2 )
  {
    v4 = result;
    result = (unsigned __int64 *)ngtcp2_ringbuf_get(result + 52, v2 - 1);
    if ( *result <= a2 )
    {
      v5 = v4[85];
      if ( v5 + 1 < 0xA )
        v6 = v5 + 1;
      else
        v6 = 10;
      v4[85] = v6;
      v4[86] = 2;
    }
  }
  return result;
}
