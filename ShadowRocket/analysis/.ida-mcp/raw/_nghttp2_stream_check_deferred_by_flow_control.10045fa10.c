// _nghttp2_stream_check_deferred_by_flow_control @ 0x10045fa10
__int64 __fastcall nghttp2_stream_check_deferred_by_flow_control(__int64 a1)
{
  if ( *(_QWORD *)(a1 + 64) )
    return (*(unsigned __int8 *)(a1 + 116) >> 2) & 1;
  else
    return 0;
}
