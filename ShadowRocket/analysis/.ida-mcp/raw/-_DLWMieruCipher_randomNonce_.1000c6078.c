// -[DLWMieruCipher randomNonce] @ 0x1000c6078
id __cdecl -[DLWMieruCipher randomNonce](DLWMieruCipher *self, SEL a2)
{
  NSMutableData *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 24));
  arc4random_buf(
    -[NSMutableData mutableBytes](objc_retainAutorelease(v3), "mutableBytes"),
    -[NSMutableData length](v3, "length"));
  -[DLWMieruCipher applyTrafficPatternToNonce:](self, "applyTrafficPatternToNonce:", v3);
  -[DLWMieruCipher applyUserHintToNonceIfNeeded:](self, "applyUserHintToNonceIfNeeded:", v3);
  -[DLWMieruCipher setGeneratedNonceCount:](
    self,
    "setGeneratedNonceCount:",
    (char *)-[DLWMieruCipher generatedNonceCount](self, "generatedNonceCount") + 1);
  return objc_autoreleaseReturnValue(v3);
}
