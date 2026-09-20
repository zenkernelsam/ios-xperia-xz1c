// _VLESS_STREAM_consume_plaintext @ 0x1004cde48
__int64 __fastcall VLESS_STREAM_consume_plaintext(__int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  bool v3; // cf
  bool v4; // zf
  unsigned __int64 v5; // x8

  if ( result && a2 )
  {
    v2 = *(_QWORD *)(result + 120);
    if ( v2 )
    {
      v3 = v2 >= a2;
      v4 = v2 == a2;
      v5 = v2 - a2;
      if ( !v4 && v3 )
      {
        *(_QWORD *)(result + 112) += a2;
      }
      else
      {
        v5 = 0;
        *(_QWORD *)(result + 112) = 0;
      }
      *(_QWORD *)(result + 120) = v5;
    }
    return sub_1004CBFD4();
  }
  return result;
}
