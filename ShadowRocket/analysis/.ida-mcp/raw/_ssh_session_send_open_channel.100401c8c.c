// _ssh_session_send_open_channel @ 0x100401c8c size=0x18
__int64 __fastcall ssh_session_send_open_channel(__int64 a1, __int64 a2, __int64 a3)
{
  if ( a1 && a2 && a3 )
    return sub_100401CA4(a1, a2, a3);
  else
    return 0xFFFFFFFFLL;
}