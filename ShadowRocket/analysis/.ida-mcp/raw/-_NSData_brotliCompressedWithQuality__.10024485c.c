// -[NSData brotliCompressedWithQuality:] @ 0x10024485c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[NSData brotliCompressedWithQuality:](NSData *self, SEL a2, int a3)
{
  __int64 v3; // x21
  size_t v5; // x20
  void *v6; // x19
  NSData *v7; // x20
  unsigned __int64 v9; // [xsp+8h] [xbp-38h] BYREF

  v3 = *(_QWORD *)&a3;
  v5 = BrotliEncoderMaxCompressedSize(-[NSData length](self, "length"));
  v6 = malloc(v5);
  v9 = v5;
  if ( !(unsigned int)BrotliEncoderCompress(
                        v3,
                        22,
                        0,
                        -[NSData length](self, "length"),
                        -[NSData bytes](objc_retainAutorelease(self), "bytes"),
                        &v9,
                        v6) )
    return objc_autoreleaseReturnValue(0);
  if ( v5 <= 0x2000 || (double)v5 * 0.8 <= (double)v9 )
    return objc_autoreleaseReturnValue(
             objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 v6,
                 v9,
                 1)));
  v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v6, v9));
  free(v6);
  return objc_autoreleaseReturnValue(v7);
}
