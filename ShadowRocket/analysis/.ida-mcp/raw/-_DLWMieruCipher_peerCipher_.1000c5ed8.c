// -[DLWMieruCipher peerCipher] @ 0x1000c5ed8
id __cdecl -[DLWMieruCipher peerCipher](DLWMieruCipher *self, SEL a2)
{
  DLWMieruCipher *v3; // x19
  NSString *v4; // x21
  NSData *v5; // x21
  DLWMieruTrafficPattern *v6; // x21
  NSMutableData *v7; // x21
  NSUInteger v8; // x22
  NSMutableData *v9; // x20
  void *v10; // x21

  v3 = objc_alloc_init(&OBJC_CLASS___DLWMieruCipher);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher userName](self, "userName"));
  -[DLWMieruCipher setUserName:](v3, "setUserName:", v4);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher key](self, "key"));
  -[DLWMieruCipher setKey:](v3, "setKey:", v5);
  objc_release(v5);
  -[DLWMieruCipher setStateless:](v3, "setStateless:", -[DLWMieruCipher stateless](self, "stateless"));
  -[DLWMieruCipher setImplicitNonceMode:](
    v3,
    "setImplicitNonceMode:",
    -[DLWMieruCipher implicitNonceMode](self, "implicitNonceMode"));
  -[DLWMieruCipher setUserHintIsMandatory:](
    v3,
    "setUserHintIsMandatory:",
    -[DLWMieruCipher userHintIsMandatory](self, "userHintIsMandatory"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher trafficPattern](self, "trafficPattern"));
  -[DLWMieruCipher setTrafficPattern:](v3, "setTrafficPattern:", v6);
  objc_release(v6);
  -[DLWMieruCipher setGeneratedNonceCount:](
    v3,
    "setGeneratedNonceCount:",
    -[DLWMieruCipher generatedNonceCount](self, "generatedNonceCount"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
    v10 = -[NSMutableData mutableCopy](v9, "mutableCopy");
    -[DLWMieruCipher setImplicitNonce:](v3, "setImplicitNonce:", v10);
    objc_release(v10);
    objc_release(v9);
  }
  return objc_autoreleaseReturnValue(v3);
}
