// _nghttp3_qpack_encoder_write_dynamic_indexed @ 0x10046925c
__int64 __fastcall nghttp3_qpack_encoder_write_dynamic_indexed(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4)
{
  bool v5; // cf
  unsigned __int64 v6; // x2
  __int64 v7; // x4
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x3

  v5 = a3 >= a4;
  v6 = a3 - a4;
  v7 = *(_QWORD *)(a1 + 48);
  if ( v5 )
  {
    v8 = a2;
    v9 = 16;
    v10 = 4;
  }
  else
  {
    v6 = ~a3 + a4;
    v8 = a2;
    v9 = 128;
    v10 = 6;
  }
  return sub_100467E14(v8, v9, v6, v10, v7);
}
