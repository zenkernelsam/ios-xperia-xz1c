// _nghttp3_conn_reject_stream @ 0x1004616a4
__int64 __fastcall nghttp3_conn_reject_stream(_QWORD *a1, __int64 a2)
{
  unsigned int (__fastcall *v4)(_QWORD *, _QWORD, __int64, _QWORD, _QWORD); // x8
  unsigned int (__fastcall *v6)(_QWORD *, _QWORD, __int64, _QWORD, _QWORD); // x8

  v4 = (unsigned int (__fastcall *)(_QWORD *, _QWORD, __int64, _QWORD, _QWORD))a1[26];
  if ( v4 && v4(a1, *(_QWORD *)(a2 + 32), 267, a1[262], *(_QWORD *)(a2 + 456)) )
    return 4294966394LL;
  v6 = (unsigned int (__fastcall *)(_QWORD *, _QWORD, __int64, _QWORD, _QWORD))a1[28];
  if ( !v6 )
    return 0;
  if ( v6(a1, *(_QWORD *)(a2 + 32), 267, a1[262], *(_QWORD *)(a2 + 456)) )
    return 4294966394LL;
  return 0;
}
