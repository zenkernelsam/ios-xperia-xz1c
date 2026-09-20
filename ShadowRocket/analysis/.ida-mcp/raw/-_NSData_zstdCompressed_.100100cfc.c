// -[NSData zstdCompressed] @ 0x100100cfc
id __cdecl -[NSData zstdCompressed](NSData *self, SEL a2)
{
  size_t v3; // x21
  NSData *v4; // x0
  NSData *v5; // x19
  __int64 v6; // x20

  v3 = ZSTD_compressBound(-[NSData length](self, "length"));
  v4 = (NSData *)malloc(v3);
  if ( v4 )
  {
    v5 = v4;
    v6 = ZSTD_compress(
           v4,
           v3,
           -[NSData bytes](objc_retainAutorelease(self), "bytes"),
           -[NSData length](self, "length"),
           1);
    if ( (unsigned int)ZSTD_isError() )
    {
      free(v5);
      v4 = 0;
    }
    else
    {
      v4 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v5,
               v6,
               1));
    }
  }
  return objc_autoreleaseReturnValue(v4);
}
