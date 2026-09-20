// _ssh_session_set_channel_close_fn @ 0x10040518c size=0xc
__int64 __fastcall ssh_session_set_channel_close_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 64) = a2;
  return result;
}