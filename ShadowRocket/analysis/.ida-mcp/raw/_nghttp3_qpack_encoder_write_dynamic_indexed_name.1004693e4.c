// _nghttp3_qpack_encoder_write_dynamic_indexed_name @ 0x1004693e4
__int64 __fastcall nghttp3_qpack_encoder_write_dynamic_indexed_name(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4,
        __int64 a5)
{
  char v6; // w9
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x3
  __int64 v9; // x2
  __int64 v10; // x4

  v6 = *(_BYTE *)(a5 + 32);
  v7 = a3 - a4;
  if ( a3 >= a4 )
  {
    v9 = 8 * (v6 & 1u);
    v8 = v7;
    v10 = 3;
  }
  else
  {
    v8 = ~a3 + a4;
    v9 = (32 * (v6 & 1)) | 0x40u;
    v10 = 4;
  }
  return sub_1004696A8(a1, a2, v9, v8, v10, a5);
}
