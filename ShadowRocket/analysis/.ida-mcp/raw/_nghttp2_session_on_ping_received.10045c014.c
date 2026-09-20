// _nghttp2_session_on_ping_received @ 0x10045c014 size=0xa4
__int64 __fastcall nghttp2_session_on_ping_received(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  unsigned int (__fastcall *v5)(__int64, __int64, _QWORD); // x8

  if ( *(_DWORD *)(a2 + 8) )
    return sub_10045B4C8(a1, a2, 4294966791LL, "PING: stream_id != 0");
  if ( (*(_BYTE *)(a1 + 2724) & 8) != 0
    || (*(_BYTE *)(a2 + 13) & 1) != 0
    || (unsigned int)sub_100459EB0(a1)
    || (result = nghttp2_session_add_ping(a1, 1, a2 + 16), !(_DWORD)result) )
  {
    v5 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
    if ( v5 && v5(a1, a2, *(_QWORD *)(a1 + 2416)) )
      return 4294966394LL;
    else
      return 0;
  }
  return result;
}