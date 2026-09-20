// _nghttp2_session_get_stream_user_data @ 0x10045f158 size=0x38
__int64 __fastcall nghttp2_session_get_stream_user_data(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp2_map_find(a1, a2);
  if ( result )
  {
    if ( (*(_BYTE *)(result + 116) & 2) != 0 || *(_DWORD *)result == 5 )
      return 0;
    else
      return *(_QWORD *)(result + 56);
  }
  return result;
}