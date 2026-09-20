// _sodium_bin2hex @ 0x100412220
__int64 __fastcall sodium_bin2hex(__int64 result, unsigned __int64 a2, unsigned __int8 *a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // x8
  _BYTE *v6; // x9
  unsigned int v7; // t1

  v4 = 2 * a4;
  if ( a4 > 0x7FFFFFFFFFFFFFFELL || v4 >= a2 )
    sodium_misuse(result, a2, a3);
  if ( a4 )
  {
    v6 = (_BYTE *)(result + 1);
    do
    {
      v7 = *a3++;
      *(v6 - 1) = (((unsigned __int16)((v7 >> 4) - 10) >> 8) & 0xD9) + (v7 >> 4) + 87;
      *v6 = (unsigned __int16)((((v7 & 0xF) - 10) & 0xD900) + ((v7 & 0xF) << 8) + 22272) >> 8;
      v6 += 2;
      --a4;
    }
    while ( a4 );
  }
  else
  {
    v4 = 0;
  }
  *(_BYTE *)(result + v4) = 0;
  return result;
}
