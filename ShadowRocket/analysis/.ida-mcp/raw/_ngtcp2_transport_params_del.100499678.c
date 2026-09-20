// _ngtcp2_transport_params_del @ 0x100499678
__int64 __fastcall ngtcp2_transport_params_del(__int64 result, void *a2)
{
  __int64 v2; // x19

  if ( result )
  {
    v2 = result;
    if ( !a2 )
      a2 = ngtcp2_mem_default();
    return ngtcp2_mem_free((__int64)a2, v2);
  }
  return result;
}
