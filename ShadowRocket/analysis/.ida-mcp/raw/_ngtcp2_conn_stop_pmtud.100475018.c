// _ngtcp2_conn_stop_pmtud @ 0x100475018
__int64 __fastcall ngtcp2_conn_stop_pmtud(__int64 a1)
{
  __int64 result; // x0

  result = *(_QWORD *)(a1 + 8464);
  if ( result )
  {
    result = ngtcp2_pmtud_del(result);
    *(_QWORD *)(a1 + 8464) = 0;
  }
  return result;
}
