// _VLESS_ENC_consume_read_contents @ 0x1004cb14c
__int64 __fastcall VLESS_ENC_consume_read_contents(__int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x9

  if ( result && a2 )
  {
    v2 = *(_QWORD *)(result + 944);
    if ( v2 >= a2 )
      v3 = a2;
    else
      v3 = *(_QWORD *)(result + 944);
    *(_QWORD *)(result + 936) += v3;
    *(_QWORD *)(result + 944) = v2 - v3;
    if ( v2 <= a2 )
      *(_QWORD *)(result + 936) = 0;
  }
  return result;
}
