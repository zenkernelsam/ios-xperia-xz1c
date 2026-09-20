// -[NSData zibCompressed] @ 0x100100c64
id __cdecl -[NSData zibCompressed](NSData *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[NSData length](self, "length") )
    v3 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSData compressedDataWithWindowBits:](self, "compressedDataWithWindowBits:", 15));
  else
    v3 = objc_retain(self);
  return objc_autoreleaseReturnValue(v3);
}
