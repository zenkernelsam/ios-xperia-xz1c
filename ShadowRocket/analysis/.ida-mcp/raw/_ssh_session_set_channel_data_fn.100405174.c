// _ssh_session_set_channel_data_fn @ 0x100405174 size=0xc
__int64 __fastcall ssh_session_set_channel_data_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 48) = a2;
  return result;
}