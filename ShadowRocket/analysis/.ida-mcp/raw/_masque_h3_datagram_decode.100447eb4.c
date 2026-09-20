// _masque_h3_datagram_decode @ 0x100447eb4
__int64 __fastcall masque_h3_datagram_decode(__int64 a1, unsigned __int64 a2, _QWORD *a3, _QWORD *a4, _QWORD *a5)
{
  __int64 result; // x0
  __int64 v11; // x8
  __int64 v12; // [xsp+8h] [xbp-38h] BYREF

  result = 0;
  if ( a1 && a3 && a4 && a5 )
  {
    v12 = 0;
    v11 = masque_varint_decode(a1, a2, &v12);
    result = 0;
    if ( v11 - 1 < a2 )
    {
      *a3 = 4 * v12;
      *a4 = a1 + v11;
      *a5 = a2 - v11;
      return v11;
    }
  }
  return result;
}
