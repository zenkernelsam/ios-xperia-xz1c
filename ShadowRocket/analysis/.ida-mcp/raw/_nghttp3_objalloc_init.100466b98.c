// _nghttp3_objalloc_init @ 0x100466b98
__int64 __fastcall nghttp3_objalloc_init(_QWORD *a1, __int64 a2, __int64 a3)
{
  nghttp3_balloc_init(a1, a2, a3);
  return nghttp3_opl_init(a1 + 7);
}
