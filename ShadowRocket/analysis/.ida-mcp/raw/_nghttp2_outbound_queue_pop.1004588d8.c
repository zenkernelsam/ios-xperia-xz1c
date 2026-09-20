// _nghttp2_outbound_queue_pop @ 0x1004588d8
__int64 *__fastcall nghttp2_outbound_queue_pop(__int64 *result)
{
  __int64 v1; // x8
  __int64 v2; // x9

  v1 = *result;
  if ( *result )
  {
    v2 = *(_QWORD *)(v1 + 144);
    *result = v2;
    *(_QWORD *)(v1 + 144) = 0;
    if ( !v2 )
      result[1] = 0;
    --result[2];
  }
  return result;
}
