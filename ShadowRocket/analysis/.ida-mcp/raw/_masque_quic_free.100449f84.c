// _masque_quic_free @ 0x100449f84
__int64 __fastcall masque_quic_free(__int64 result)
{
  __int64 v1; // x19

  if ( result )
  {
    v1 = result;
    result = *(_QWORD *)(result + 528);
    if ( result )
    {
      result = ngtcp2_conn_del(result);
      *(_QWORD *)(v1 + 528) = 0;
    }
  }
  return result;
}
