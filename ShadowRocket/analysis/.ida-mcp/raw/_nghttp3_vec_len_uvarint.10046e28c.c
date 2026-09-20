// _nghttp3_vec_len_uvarint @ 0x10046e28c
__int64 __fastcall nghttp3_vec_len_uvarint(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x9
  unsigned __int64 *v4; // x8
  unsigned __int64 v5; // x11
  unsigned __int64 v6; // t1
  __int64 v7; // x8

  v3 = 0;
  if ( a3 )
  {
    v4 = (unsigned __int64 *)(a2 + 8);
    while ( 1 )
    {
      v6 = *v4;
      v4 += 2;
      v5 = v6;
      if ( v6 > 0x3FFFFFFFFFFFFFFFLL - v3 )
        return 0xFFFFFFFFLL;
      v3 += v5;
      if ( !--a3 )
        goto LABEL_5;
    }
  }
  else
  {
LABEL_5:
    v7 = 0;
    *a1 = v3;
  }
  return v7;
}
