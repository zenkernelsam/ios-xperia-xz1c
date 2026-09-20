// _ssh_session_set_max_channels @ 0x100401fb8 size=0x14
__int64 __fastcall ssh_session_set_max_channels(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 198832) = a2;
  return result;
}