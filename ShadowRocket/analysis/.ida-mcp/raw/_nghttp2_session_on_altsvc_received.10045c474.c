// _nghttp2_session_on_altsvc_received @ 0x10045c474 size=0xbc
__int64 __fastcall nghttp2_session_on_altsvc_received(_QWORD *a1, __int64 a2)
{
  __int64 v4; // x21
  __int64 v5; // x1
  __int64 v6; // x8
  __int64 result; // x0
  unsigned int (__fastcall *v9)(_QWORD *, __int64, _QWORD); // x8
  unsigned int (__fastcall *v10)(_QWORD *, __int64, __int64, _QWORD); // x8

  v4 = *(_QWORD *)(a2 + 16);
  v5 = *(unsigned int *)(a2 + 8);
  v6 = *(_QWORD *)(v4 + 8);
  if ( !(_DWORD)v5 )
  {
    if ( v6 )
      goto LABEL_11;
LABEL_15:
    v10 = (unsigned int (__fastcall *)(_QWORD *, __int64, __int64, _QWORD))a1[273];
    if ( !v10 || !v10(a1, a2, 4294966791LL, a1[302]) )
      return 0;
    return 4294966394LL;
  }
  if ( v6 )
    goto LABEL_15;
  result = nghttp2_map_find(a1, v5);
  if ( !result )
    return result;
  if ( (*(_BYTE *)(result + 116) & 2) != 0 )
    return 0;
  if ( *(_DWORD *)result == 3 || *(_DWORD *)result == 5 )
    return 0;
LABEL_11:
  if ( !*(_QWORD *)(v4 + 24) )
    goto LABEL_15;
  v9 = (unsigned int (__fastcall *)(_QWORD *, __int64, _QWORD))a1[272];
  if ( v9 && v9(a1, a2, a1[302]) )
    return 4294966394LL;
  return 0;
}