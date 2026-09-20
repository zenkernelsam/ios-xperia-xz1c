// _nghttp2_frame_iv_copy @ 0x100454408
void *__fastcall nghttp2_frame_iv_copy(const void *a1, __int64 a2, __int64 a3)
{
  size_t v3; // x19
  void *v5; // x0

  v3 = 8 * a2;
  if ( 8 * a2 && (v5 = (void *)nghttp2_mem_malloc(a3, 8 * a2)) != 0 )
    return memcpy(v5, a1, v3);
  else
    return 0;
}
