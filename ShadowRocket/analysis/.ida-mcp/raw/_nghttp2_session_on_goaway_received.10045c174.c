// _nghttp2_session_on_goaway_received @ 0x10045c174 size=0xcc
__int64 __fastcall nghttp2_session_on_goaway_received(__int64 a1, __int64 a2)
{
  const char *v3; // x3
  int v4; // w8
  unsigned int (__fastcall *v6)(__int64, __int64, _QWORD); // x8

  if ( *(_DWORD *)(a2 + 8) )
  {
    v3 = "GOAWAY: stream_id != 0";
    return sub_10045B4C8(a1, a2, 4294966791LL, v3);
  }
  v4 = *(_DWORD *)(a2 + 16);
  if ( v4 >= 1 && (((*(_BYTE *)(a1 + 2739) == 0) ^ v4) & 1) != 0 || *(_DWORD *)(a1 + 2632) < v4 )
  {
    v3 = "GOAWAY: invalid last_stream_id";
    return sub_10045B4C8(a1, a2, 4294966791LL, v3);
  }
  *(_BYTE *)(a1 + 2740) |= 8u;
  *(_DWORD *)(a1 + 2632) = *(_DWORD *)(a2 + 16);
  v6 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
  if ( v6 && v6(a1, a2, *(_QWORD *)(a1 + 2416)) )
    return 4294966394LL;
  else
    return sub_10045C240(a1);
}