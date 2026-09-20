// _masque_quic_handle_expiry @ 0x10044a074
__int64 __fastcall masque_quic_handle_expiry(__int64 a1, unsigned __int64 a2)
{
  __int64 v3; // x0
  unsigned __int64 expiry; // x0
  __int64 result; // x0
  const char *v8; // x0

  if ( !a1 )
    return 4294967294LL;
  v3 = *(_QWORD *)(a1 + 528);
  if ( !v3 )
    return 4294967294LL;
  expiry = ngtcp2_conn_get_expiry(v3, a2);
  if ( expiry == -1 || expiry > a2 )
    return 0;
  result = ngtcp2_conn_handle_expiry(*(_QWORD *)(a1 + 528), a2);
  if ( (_DWORD)result )
  {
    if ( (_DWORD)result == -238 )
    {
      if ( *(_BYTE *)(a1 + 128) == 1 )
      {
        if ( *(_QWORD *)(a1 + 136) )
          masque_log_write(a1, 1, "masque quic: idle timeout");
      }
      return 4294967289LL;
    }
    else
    {
      if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
      {
        v8 = (const char *)ngtcp2_strerror(result);
        masque_log_write(a1, 0, "masque quic: handle expiry failed: %s", v8);
      }
      return 4294967291LL;
    }
  }
  return result;
}
