// _ssh_session_set_blocking @ 0x100401fcc size=0xc
__int64 __fastcall ssh_session_set_blocking(__int64 result, int a2)
{
  if ( result )
    *(_DWORD *)(result + 180) = a2;
  return result;
}