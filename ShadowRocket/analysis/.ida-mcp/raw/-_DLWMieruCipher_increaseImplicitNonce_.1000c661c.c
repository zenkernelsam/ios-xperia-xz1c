// -[DLWMieruCipher increaseImplicitNonce] @ 0x1000c661c
void __cdecl -[DLWMieruCipher increaseImplicitNonce](DLWMieruCipher *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSMutableData *v5; // x20
  void *v6; // x21
  NSMutableData *v7; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
    v6 = -[NSMutableData mutableBytes](objc_retainAutorelease(v5), "mutableBytes");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
    -[DLWMieruCipher increaseNonceBytes:length:](
      self,
      "increaseNonceBytes:length:",
      v6,
      -[NSMutableData length](v7, "length"));
    objc_release(v7);
    objc_release(v5);
  }
}
