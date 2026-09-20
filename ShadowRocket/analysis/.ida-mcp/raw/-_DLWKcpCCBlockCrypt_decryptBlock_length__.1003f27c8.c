// -[DLWKcpCCBlockCrypt decryptBlock:length:] @ 0x1003f27c8
unsigned __int64 __cdecl -[DLWKcpCCBlockCrypt decryptBlock:length:](
        DLWKcpCCBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  char *dataOut; // x20
  NSData *v8; // x23
  const void *v9; // x24
  unsigned __int64 v10; // x21
  size_t v12; // [xsp+20h] [xbp-40h] BYREF

  dataOut = (char *)&v12 - ((a4 + 15) & 0xFFFFFFFFFFFFFFF0LL);
  v12 = 0;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](self, "derivedKey"));
  v9 = -[NSData bytes](objc_retainAutorelease(v8), "bytes");
  objc_release(v8);
  if ( CCCrypt(
         1u,
         -[DLWKcpCCBlockCrypt algorithm](self, "algorithm"),
         2u,
         v9,
         -[DLWKcpBlockCrypt keySize](self, "keySize"),
         0,
         a3,
         a4,
         dataOut,
         a4,
         &v12) )
  {
    NSLog(&CFSTR("decrypt data error").isa);
  }
  v10 = v12;
  memcpy(a3, dataOut, v12);
  return v10;
}
