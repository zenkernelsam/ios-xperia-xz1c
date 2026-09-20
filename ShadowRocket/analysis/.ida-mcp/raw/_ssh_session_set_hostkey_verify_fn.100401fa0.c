// _ssh_session_set_hostkey_verify_fn @ 0x100401fa0 size=0xc
__int64 __fastcall ssh_session_set_hostkey_verify_fn(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 24) = a2;
  return result;
}