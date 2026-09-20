// -[NSData gzipDecompressed] @ 0x100100b34
id __cdecl -[NSData gzipDecompressed](NSData *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[NSData length](self, "length") && -[NSData isGzippedData](self, "isGzippedData") )
    v3 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData decompressedDataWithWindowBits:](self, "decompressedDataWithWindowBits:", 31));
  else
    v3 = objc_retain(self);
  return objc_autoreleaseReturnValue(v3);
}
