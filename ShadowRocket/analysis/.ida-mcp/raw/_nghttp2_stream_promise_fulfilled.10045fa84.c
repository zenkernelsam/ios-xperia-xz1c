// _nghttp2_stream_promise_fulfilled @ 0x10045fa84
__int64 __fastcall nghttp2_stream_promise_fulfilled(__int64 result)
{
  *(_DWORD *)result = 2;
  *(_BYTE *)(result + 116) &= ~1u;
  return result;
}
