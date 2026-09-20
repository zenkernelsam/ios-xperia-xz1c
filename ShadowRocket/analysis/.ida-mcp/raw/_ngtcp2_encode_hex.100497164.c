// _ngtcp2_encode_hex @ 0x100497164
_BYTE *__fastcall ngtcp2_encode_hex(_BYTE *result, char *a2, __int64 a3)
{
  char v3; // t1
  _BYTE *v4; // x9

  if ( a3 )
  {
    do
    {
      *result = a0123456789abcd_3[(unsigned __int64)(unsigned __int8)*a2 >> 4];
      v3 = *a2++;
      v4 = result + 2;
      result[1] = a0123456789abcd_3[v3 & 0xF];
      result += 2;
      --a3;
    }
    while ( a3 );
    return v4;
  }
  return result;
}
