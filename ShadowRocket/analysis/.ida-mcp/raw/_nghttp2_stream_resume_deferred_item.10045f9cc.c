// _nghttp2_stream_resume_deferred_item @ 0x10045f9cc
__int64 __fastcall nghttp2_stream_resume_deferred_item(__int64 result, __int64 a2)
{
  if ( !*(_QWORD *)(result + 64) )
    sub_100525990(result, a2);
  *(_BYTE *)(result + 116) &= ~(_BYTE)a2;
  return result;
}
