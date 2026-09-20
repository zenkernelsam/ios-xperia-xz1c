// _ssh_session_set_send_fn @ 0x100401f88 size=0xc
__int64 __fastcall ssh_session_set_send_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 8) = a2;
  return result;
}