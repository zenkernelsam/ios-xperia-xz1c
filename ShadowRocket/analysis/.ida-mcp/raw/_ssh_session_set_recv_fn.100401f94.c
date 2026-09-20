// _ssh_session_set_recv_fn @ 0x100401f94 size=0xc
__int64 __fastcall ssh_session_set_recv_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 16) = a2;
  return result;
}