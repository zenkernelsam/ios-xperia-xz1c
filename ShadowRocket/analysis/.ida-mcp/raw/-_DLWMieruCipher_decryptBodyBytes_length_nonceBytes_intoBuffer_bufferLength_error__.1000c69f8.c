// -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:] @ 0x1000c69f8
bool __cdecl -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:intoBuffer:bufferLength:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        const void *a5,
        void *a6,
        unsigned __int64 a7,
        id *a8)
{
  NSData *v15; // x26
  void *v16; // x27
  NSData *v17; // x26
  int v18; // w22
  const __CFString *v19; // x2
  id v21; // x20
  id v22; // x0
  __int64 v23; // [xsp+8h] [xbp-58h] BYREF

  if ( a4 >= 0x10 && a4 - 16 == a7 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher key](self, "key"));
    v16 = -[NSData length](v15, "length");
    objc_release(v15);
    if ( v16 == (void *)32 )
    {
      v23 = 0;
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher key](self, "key"));
      v18 = sub_100004ADC(a6, &v23, 0, a3, a4, 0, 0, a5, -[NSData bytes](objc_retainAutorelease(v17), "bytes"));
      objc_release(v17);
      if ( v18 )
      {
        if ( a8 )
        {
          v19 = CFSTR("xchacha20 decrypt failed");
LABEL_11:
          v21 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher errorWithDescription:](self, "errorWithDescription:", v19));
          v22 = objc_autorelease(v21);
          *a8 = v21;
          return 0;
        }
        return 0;
      }
      if ( v23 == a7 )
        return 1;
    }
  }
  if ( a8 )
  {
    v19 = CFSTR("invalid mieru decrypt parameters");
    goto LABEL_11;
  }
  return 0;
}
