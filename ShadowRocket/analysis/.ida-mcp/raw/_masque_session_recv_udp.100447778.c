// _masque_session_recv_udp @ 0x100447778 size=0x8c
__int64 __fastcall masque_session_recv_udp(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v4; // x20
  __int64 v7; // x0

  v4 = 4294967294LL;
  if ( a1 && a2 && a3 )
  {
    if ( *(_DWORD *)a1 )
    {
      return 4294967286LL;
    }
    else
    {
      *(_QWORD *)(a1 + 480) = a4;
      v7 = masque_quic_recv_udp(a1);
      if ( (_DWORD)v7 )
      {
        v4 = v7;
        masque_set_error(a1, v7);
      }
      else if ( (masque_session_tick(a1, a4) & 0x80000000) != 0 )
      {
        return *(unsigned int *)(a1 + 148);
      }
      else
      {
        return 0;
      }
    }
  }
  return v4;
}