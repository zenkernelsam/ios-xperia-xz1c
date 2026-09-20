// _ssh_session_keepalive_config @ 0x10040221c size=0x34
time_t __fastcall ssh_session_keepalive_config(time_t result, int a2, int a3)
{
  time_t v3; // x19

  if ( result )
  {
    v3 = result;
    *(_DWORD *)(result + 104) = a2;
    *(_DWORD *)(result + 108) = a3;
    if ( a3 )
    {
      result = time(0);
      *(_QWORD *)(v3 + 112) = result;
    }
  }
  return result;
}