// _nghttp2_session_resume_data @ 0x10045f250 size=0x68
__int64 __fastcall nghttp2_session_resume_data(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x20
  __int64 result; // x0

  v3 = nghttp2_map_find(a1, a2);
  if ( !v3 )
    return 4294966795LL;
  v4 = v3;
  if ( (*(_BYTE *)(v3 + 116) & 2) != 0 || *(_DWORD *)v3 == 5 || !(unsigned int)nghttp2_stream_check_deferred_item(v3) )
    return 4294966795LL;
  LODWORD(result) = sub_10045F2B8(a1, v4, 8);
  if ( (int)result <= -901 )
    return (unsigned int)result;
  else
    return 0;
}