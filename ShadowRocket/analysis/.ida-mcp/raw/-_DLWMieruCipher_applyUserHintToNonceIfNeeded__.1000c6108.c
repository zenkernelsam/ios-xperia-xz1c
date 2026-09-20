// -[DLWMieruCipher applyUserHintToNonceIfNeeded:] @ 0x1000c6108
void __cdecl -[DLWMieruCipher applyUserHintToNonceIfNeeded:](DLWMieruCipher *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x21
  NSUInteger v6; // x22
  NSString *v7; // x21
  NSData *v8; // x20
  void *v9; // x21
  char *v10; // x0
  CC_SHA256_CTX v11; // [xsp+0h] [xbp-B0h] BYREF
  unsigned __int8 md[32]; // [xsp+68h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWMieruCipher userHintIsMandatory](self, "userHintIsMandatory") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher userName](self, "userName"));
    v6 = -[NSString length](v5, "length");
    objc_release(v5);
    if ( v6 )
    {
      if ( (unsigned __int64)objc_msgSend(v4, "length") >= 0x14 )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher userName](self, "userName"));
        v8 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v7, "dataUsingEncoding:", 4));
        objc_release(v7);
        CC_SHA256_Init(&v11);
        CC_SHA256_Update(
          &v11,
          -[NSData bytes](objc_retainAutorelease(v8), "bytes"),
          (CC_LONG)-[NSData length](v8, "length"));
        CC_SHA256_Update(&v11, objc_msgSend(objc_retainAutorelease(v4), "bytes"), 0x10u);
        CC_SHA256_Final(md, &v11);
        v9 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
        v10 = (char *)objc_msgSend(v4, "length");
        *(_DWORD *)&v10[(_QWORD)v9 - 4] = *(_DWORD *)md;
        objc_release(v8);
      }
    }
  }
  objc_release(v4);
}
