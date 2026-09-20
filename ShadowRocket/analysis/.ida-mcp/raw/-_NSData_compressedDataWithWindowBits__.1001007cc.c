// -[NSData compressedDataWithWindowBits:] @ 0x1001007cc
id __cdecl -[NSData compressedDataWithWindowBits:](NSData *self, SEL a2, int a3)
{
  NSMutableData *v6; // x19
  uLong total_out; // x20
  char *v8; // x0
  unsigned int v9; // w0
  void *v10; // x20
  z_stream v11; // [xsp+0h] [xbp-80h] BYREF

  memset(&v11.avail_in, 0, 104);
  v11.avail_in = (unsigned int)-[NSData length](self, "length");
  v11.next_in = (Bytef *)-[NSData bytes](objc_retainAutorelease(self), "bytes");
  v11.avail_out = 0;
  if ( deflateInit2_(&v11, -1, 8, a3, 8, 0, "1.2.12", 112) )
    return objc_autoreleaseReturnValue(0);
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 0x4000));
  while ( !v11.avail_out )
  {
    total_out = v11.total_out;
    if ( total_out >= -[NSMutableData length](v6, "length") )
      -[NSMutableData setLength:](v6, "setLength:", (char *)-[NSMutableData length](v6, "length") + 0x4000);
    v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v6), "mutableBytes");
    v11.next_out = (Bytef *)&v8[v11.total_out];
    v9 = (unsigned int)-[NSMutableData length](v6, "length");
    v11.avail_out = v9 - LODWORD(v11.total_out);
    deflate(&v11, 4);
  }
  deflateEnd(&v11);
  -[NSMutableData setLength:](v6, "setLength:", v11.total_out);
  if ( !v6 )
    return objc_autoreleaseReturnValue(0);
  v10 = -[NSMutableData copy](v6, "copy");
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
