// _ssh_session_set_disconnect_fn @ 0x100401fac size=0xc
__int64 __fastcall ssh_session_set_disconnect_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 80) = a2;
  return result;
}