// -[NSData zipRawCompressed] @ 0x100100bdc
id __cdecl -[NSData zipRawCompressed](NSData *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[NSData length](self, "length") )
    v3 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData compressedDataWithWindowBits:](self, "compressedDataWithWindowBits:", 4294967281LL));
  else
    v3 = objc_retain(self);
  return objc_autoreleaseReturnValue(v3);
}
