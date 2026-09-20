// -[NSData decompressedDataWithWindowBits:] @ 0x100100920
id __cdecl -[NSData decompressedDataWithWindowBits:](NSData *self, SEL a2, int a3)
{
  NSMutableData *v6; // x20
  uLong total_out; // x21
  char *v8; // x0
  unsigned int v9; // w0
  int v10; // w0
  int v11; // w21
  bool v12; // zf
  uLong v13; // x2
  void *v14; // x19
  z_stream v15; // [xsp+0h] [xbp-90h] BYREF

  memset(&v15.avail_in, 0, 104);
  v15.avail_in = (unsigned int)-[NSData length](self, "length");
  v15.next_in = (Bytef *)-[NSData bytes](objc_retainAutorelease(self), "bytes");
  v15.avail_out = 0;
  if ( inflateInit2_(&v15, a3, "1.2.12", 112) )
    return objc_autoreleaseReturnValue(0);
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithCapacity:](
           &OBJC_CLASS___NSMutableData,
           "dataWithCapacity:",
           2 * -[NSData length](self, "length")));
  do
  {
    total_out = v15.total_out;
    if ( total_out >= -[NSMutableData length](v6, "length") )
      -[NSMutableData setLength:](
        v6,
        "setLength:",
        (char *)-[NSMutableData length](v6, "length") + (-[NSData length](self, "length") >> 1));
    v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v6), "mutableBytes");
    v15.next_out = (Bytef *)&v8[v15.total_out];
    v9 = (unsigned int)-[NSMutableData length](v6, "length");
    v15.avail_out = v9 - LODWORD(v15.total_out);
    v10 = inflate(&v15, 2);
  }
  while ( !v10 );
  v11 = v10;
  v12 = !inflateEnd(&v15) && v11 == 1;
  v13 = v12 ? v15.total_out : 0LL;
  -[NSMutableData setLength:](v6, "setLength:", v13);
  if ( !v6 )
    return objc_autoreleaseReturnValue(0);
  v14 = -[NSMutableData copy](v6, "copy");
  objc_release(v6);
  return objc_autoreleaseReturnValue(v14);
}
