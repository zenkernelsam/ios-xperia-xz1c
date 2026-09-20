// _nghttp3_stream_write_headers @ 0x10046cee4
__int64 __fastcall nghttp3_stream_write_headers(__int64 a1, __int64 a2)
{
  if ( !*(_QWORD *)(a1 + 448) )
    sub_100527330(a1, a2);
  return nghttp3_stream_write_header_block();
}
