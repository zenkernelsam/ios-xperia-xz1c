// _sodium_add @ 0x100418800
unsigned __int8 *__fastcall sodium_add(unsigned __int8 *result, unsigned __int8 *a2, __int64 a3)
{
  __int16 v3; // w8
  __int16 v4; // t1
  __int16 v5; // w8

  if ( a3 )
  {
    v3 = 0;
    do
    {
      v4 = *a2++;
      v5 = v3 + *result + v4;
      *result++ = v5;
      v3 = HIBYTE(v5);
      --a3;
    }
    while ( a3 );
  }
  return result;
}
