// -[NSData dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:] @ 0x10000e25c
id __cdecl -[NSData dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:](
        NSData *self,
        SEL a2,
        unsigned int a3,
        id a4,
        const void *a5,
        const void *a6,
        unsigned __int64 a7,
        unsigned __int64 a8)
{
  id v13; // x0
  void *v14; // x19
  NSMutableData *v15; // x26
  NSMutableData *v16; // x25
  size_t v18; // [xsp+18h] [xbp-58h] BYREF

  v13 = objc_retain(a4);
  v14 = v13;
  v15 = 0;
  if ( a5 && a6 && a7 )
  {
    if ( objc_msgSend(v13, "length") == (void *)32 )
    {
      v18 = 0;
      v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", a7 + a8 + 16));
      v15 = 0;
      if ( !CCCrypt(
              a3,
              0,
              1u,
              objc_msgSend(objc_retainAutorelease(v14), "bytes"),
              (size_t)objc_msgSend(v14, "length"),
              a5,
              a6,
              a7,
              (char *)-[NSMutableData mutableBytes](objc_retainAutorelease(v16), "mutableBytes") + a8,
              -[NSMutableData length](v16, "length") - a8,
              &v18) )
      {
        -[NSMutableData setLength:](v16, "setLength:", v18 + a8);
        v15 = objc_retain(v16);
      }
      objc_release(v16);
    }
    else
    {
      v15 = 0;
    }
  }
  objc_release(v14);
  return objc_autoreleaseReturnValue(v15);
}
