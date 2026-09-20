// _masque_h3_advertise_default_routes @ 0x1004493cc
__int64 __fastcall masque_h3_advertise_default_routes(__int64 a1)
{
  __int64 v2; // x0
  __int64 result; // x0
  const char *v4; // x0
  char v5; // [xsp+Ch] [xbp-44h] BYREF
  unsigned __int64 v6; // [xsp+Dh] [xbp-43h]
  __int16 v7; // [xsp+15h] [xbp-3Bh]
  __int64 v8; // [xsp+17h] [xbp-39h]
  __int64 v9; // [xsp+1Fh] [xbp-31h]
  __int64 v10; // [xsp+27h] [xbp-29h]
  __int64 v11; // [xsp+2Fh] [xbp-21h]
  char v12; // [xsp+37h] [xbp-19h]

  if ( !a1 || !*(_QWORD *)(a1 + 656) || (*(_QWORD *)(a1 + 520) & 0x8000000000000000LL) != 0 )
    return 4294967294LL;
  v5 = 4;
  v6 = 0xFFFFFFFF00000000LL;
  v7 = 1536;
  v9 = 0;
  v8 = 0;
  v10 = -1;
  v11 = -1;
  v12 = 0;
  v2 = masque_capsule_encode(a1 + 691, 0x100u, 3, &v5, 0x2Cu);
  if ( !v2 )
    return 0xFFFFFFFFLL;
  *(_QWORD *)(a1 + 952) = v2;
  *(_QWORD *)(a1 + 960) = 0;
  result = nghttp3_conn_resume_stream(*(_QWORD *)(a1 + 656), *(_QWORD *)(a1 + 520));
  if ( (_DWORD)result )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 )
    {
      if ( *(_QWORD *)(a1 + 136) )
      {
        v4 = (const char *)nghttp3_strerror(result);
        masque_log_write(a1, 0, "masque h3: resume CONNECT stream failed: %s", v4);
      }
    }
    return 4294967290LL;
  }
  return result;
}
