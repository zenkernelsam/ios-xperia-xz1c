// _VLESS_STREAM_consume_buf @ 0x1004cea44
__int64 __fastcall VLESS_STREAM_consume_buf(__int64 result, __int64 a2, int a3)
{
  unsigned __int64 v3; // x1

  if ( result )
  {
    if ( a2 )
    {
      v3 = *(_QWORD *)(a2 + 40);
      if ( v3 )
      {
        if ( a3 )
          return VLESS_STREAM_consume_ciphertext(result, v3);
        else
          return VLESS_STREAM_consume_plaintext(result, v3);
      }
    }
  }
  return result;
}
