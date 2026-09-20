// _masque_session_recv_packet @ 0x1004479bc size=0x3c
__int64 __fastcall masque_session_recv_packet(_DWORD *a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0

  result = 4294967294LL;
  if ( a1 && a2 && a3 )
  {
    if ( *a1 )
    {
      if ( *a1 == 1 )
        return masque_session_recv_stream(a1);
      else
        return 4294967286LL;
    }
    else
    {
      return masque_session_recv_udp(a1);
    }
  }
  return result;
}