// _nghttp2_session_send @ 0x10045ae98 size=0xb0
__int64 __fastcall nghttp2_session_send(_QWORD *a1)
{
  _QWORD *v1; // x19
  __int64 v2; // x20
  __int64 (__fastcall *v3)(_QWORD *, __int64, __int64, _QWORD, _QWORD); // x8
  __int64 v4; // x0
  __int64 v5; // x8
  __int64 v6; // x9
  __int64 v8; // [xsp+8h] [xbp-18h] BYREF

  v1 = a1;
  v8 = 0;
  while ( 1 )
  {
    v2 = sub_100459FFC(a1, &v8, 0);
    if ( v2 < 1 )
      break;
    v3 = (__int64 (__fastcall *)(_QWORD *, __int64, __int64, _QWORD, _QWORD))v1[269];
    if ( !v3 )
      v3 = (__int64 (__fastcall *)(_QWORD *, __int64, __int64, _QWORD, _QWORD))v1[268];
    v4 = v3(v1, v8, v2, 0, v1[302]);
    if ( v4 < 0 )
    {
      if ( v4 != -504 )
        return 4294966394LL;
      v5 = v1[58];
      v6 = *(_QWORD *)(v5 + 24) - v2;
      v2 = 0;
      *(_QWORD *)(v5 + 24) = v6;
      return v2;
    }
    *(_QWORD *)(v1[58] + 24LL) += v4 - v2;
    a1 = v1;
  }
  return v2;
}