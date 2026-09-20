// -[NSData zipRawDecompressed] @ 0x100100c20
id __cdecl -[NSData zipRawDecompressed](NSData *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[NSData length](self, "length") )
    v3 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData decompressedDataWithWindowBits:](self, "decompressedDataWithWindowBits:", 4294967281LL));
  else
    v3 = objc_retain(self);
  return objc_autoreleaseReturnValue(v3);
}
