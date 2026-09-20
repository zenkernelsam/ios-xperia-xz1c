// _sodium_increment @ 0x1004187dc
unsigned __int8 *__fastcall sodium_increment(unsigned __int8 *result, __int64 a2)
{
  __int16 v2; // w8
  __int16 v3; // w8

  if ( a2 )
  {
    v2 = 1;
    do
    {
      v3 = v2 + *result;
      *result++ = v3;
      v2 = HIBYTE(v3);
      --a2;
    }
    while ( a2 );
  }
  return result;
}
