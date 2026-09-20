// -[DLWSnappyStreamWriter input:length:] @ 0x1003f3eb0
int __cdecl -[DLWSnappyStreamWriter input:length:](
        DLWSnappyStreamWriter *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  __int64 v7; // x22

  if ( a4 )
  {
    v4 = a4;
    do
    {
      if ( v4 >= 0x8000 )
        v7 = 0x8000;
      else
        v7 = v4;
      -[DLWSnappyStreamWriter writeBytes:length:](self, "writeBytes:length:", a3, v7);
      a3 = (char *)a3 + v7;
      v4 -= v7;
    }
    while ( v4 );
  }
  return 0;
}
