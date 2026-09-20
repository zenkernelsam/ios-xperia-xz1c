// _nghttp2_outbound_queue_push @ 0x1004588b8
_QWORD *__fastcall nghttp2_outbound_queue_push(_QWORD *result, __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  _QWORD *v4; // x8

  v2 = result[1];
  v3 = result[2];
  if ( v2 )
    v4 = (_QWORD *)(v2 + 144);
  else
    v4 = result;
  *v4 = a2;
  result[1] = a2;
  result[2] = v3 + 1;
  return result;
}
