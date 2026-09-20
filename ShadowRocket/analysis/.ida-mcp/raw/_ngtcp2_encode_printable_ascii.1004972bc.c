// _ngtcp2_encode_printable_ascii @ 0x1004972bc
char *__fastcall ngtcp2_encode_printable_ascii(char *result, unsigned __int8 *a2, __int64 a3)
{
  char v3; // w9
  int v4; // t1

  for ( ; a3; --a3 )
  {
    v4 = *a2++;
    v3 = v4;
    if ( (unsigned int)(v4 - 32) >= 0x5F )
      v3 = 46;
    *result++ = v3;
  }
  return result;
}
