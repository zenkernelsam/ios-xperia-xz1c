// -[NSData zipDecompressed] @ 0x100100ca8
id __cdecl -[NSData zipDecompressed](NSData *self, SEL a2)
{
  __int64 v3; // x2
  NSData *v4; // x0

  if ( -[NSData length](self, "length") )
  {
    if ( -[NSData isZippedData](self, "isZippedData") )
      v3 = 15;
    else
      v3 = 4294967281LL;
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData decompressedDataWithWindowBits:](self, "decompressedDataWithWindowBits:", v3));
  }
  else
  {
    v4 = objc_retain(self);
  }
  return objc_autoreleaseReturnValue(v4);
}
