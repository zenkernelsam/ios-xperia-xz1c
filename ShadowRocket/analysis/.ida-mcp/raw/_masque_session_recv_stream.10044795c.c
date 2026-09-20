// _masque_session_recv_stream @ 0x10044795c size=0x60
__int64 __fastcall masque_session_recv_stream(_DWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x19

  v3 = 4294967294LL;
  if ( a1 && a2 && a3 )
  {
    if ( *a1 == 1 )
    {
      v3 = masque_h2_recv_stream(a1);
      if ( (_DWORD)v3 )
        masque_set_error(a1, v3);
    }
    else
    {
      return 4294967286LL;
    }
  }
  return v3;
}