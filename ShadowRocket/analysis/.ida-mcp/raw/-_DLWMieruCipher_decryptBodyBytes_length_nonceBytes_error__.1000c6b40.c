// -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:error:] @ 0x1000c6b40
id __cdecl -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        const void *a5,
        id *a6)
{
  NSMutableData *v8; // x21
  NSMutableData *v12; // x20

  if ( a4 > 0xF )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", a4 - 16));
    if ( -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:](
           self,
           "decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:",
           a3,
           a4,
           a5,
           -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes"),
           -[NSMutableData length](v12, "length"),
           a6) )
    {
      v8 = objc_retain(v12);
    }
    else
    {
      v8 = 0;
    }
    objc_release(v12);
  }
  else
  {
    v8 = 0;
    if ( a6 )
      *a6 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                -[DLWMieruCipher errorWithDescription:](
                  self,
                  "errorWithDescription:",
                  CFSTR("invalid mieru decrypt parameters"))));
  }
  return objc_autoreleaseReturnValue(v8);
}
