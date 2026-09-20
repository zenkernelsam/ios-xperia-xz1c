// _ssh_session_set_channel_eof_fn @ 0x100405180 size=0xc
__int64 __fastcall ssh_session_set_channel_eof_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 56) = a2;
  return result;
}