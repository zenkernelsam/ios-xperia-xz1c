// _nghttp3_balloc_init @ 0x100460c94
__int64 __fastcall nghttp3_balloc_init(_QWORD *a1, __int64 a2, __int64 a3)
{
  if ( (a2 & 0xF) != 0 )
    sub_100525C10(a1, a2);
  *a1 = a3;
  a1[1] = a2;
  a1[2] = 0;
  return nghttp3_buf_wrap_init(a1 + 3, "", 0);
}
