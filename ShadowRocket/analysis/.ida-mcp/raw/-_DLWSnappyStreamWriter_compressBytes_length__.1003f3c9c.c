// -[DLWSnappyStreamWriter compressBytes:length:] @ 0x1003f3c9c
unsigned __int64 __cdecl -[DLWSnappyStreamWriter compressBytes:length:](
        DLWSnappyStreamWriter *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  snappy_compress((int)a3, (snappy *)a4);
  if ( (float)((float)0x8000uLL / (float)a4) <= 0.875 )
    return 0x8000;
  else
    return a4;
}
