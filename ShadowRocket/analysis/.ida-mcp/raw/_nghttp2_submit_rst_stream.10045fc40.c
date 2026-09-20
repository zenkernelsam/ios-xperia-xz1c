// _nghttp2_submit_rst_stream @ 0x10045fc40
__int64 __fastcall nghttp2_submit_rst_stream(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  if ( (_DWORD)a3 )
    return nghttp2_session_add_rst_stream_continue(a1, a3, a4, 0);
  else
    return 4294966795LL;
}
