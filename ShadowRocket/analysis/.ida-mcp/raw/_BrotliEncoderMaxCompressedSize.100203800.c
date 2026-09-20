// _BrotliEncoderMaxCompressedSize @ 0x100203800
__int64 __fastcall BrotliEncoderMaxCompressedSize(unsigned __int64 a1)
{
  unsigned __int64 v1; // x9

  v1 = a1 + 4 * (a1 >> 14) + 6;
  if ( v1 < a1 )
    v1 = 0;
  if ( a1 )
    return v1;
  else
    return 2;
}
