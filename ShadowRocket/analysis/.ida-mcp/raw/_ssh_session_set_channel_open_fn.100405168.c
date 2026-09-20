// _ssh_session_set_channel_open_fn @ 0x100405168 size=0xc
__int64 __fastcall ssh_session_set_channel_open_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 40) = a2;
  return result;
}