// -[NSData dlw_encryptedNetworkData] @ 0x10000e3a4
id __cdecl -[NSData dlw_encryptedNetworkData](NSData *self, SEL a2)
{
  id v4; // x19
  id v5; // x20
  char *v6; // x0
  id v7; // x21
  __int128 bytes; // [xsp+8h] [xbp-38h] BYREF

  if ( !-[NSData length](self, "length") || -[NSData dlw_isEncryptedNetworkData](self, "dlw_isEncryptedNetworkData") )
    return objc_autoreleaseReturnValue(objc_retain(self));
  v4 = objc_retainAutoreleasedReturnValue(-[NSData dlw_networkDataEncryptionKey](self, "dlw_networkDataEncryptionKey"));
  if ( SecRandomCopyBytes(kSecRandomDefault, 0x10u, &bytes) )
    arc4random_buf(&bytes, 0x10u);
  v5 = objc_retainAutoreleasedReturnValue(
         -[NSData dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:](
           self,
           "dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:",
           0,
           v4,
           &bytes,
           -[NSData bytes](objc_retainAutorelease(self), "bytes"),
           -[NSData length](self, "length"),
           23));
  if ( objc_msgSend(v5, "length") )
  {
    v6 = (char *)objc_msgSend(objc_retainAutorelease(v5), "mutableBytes");
    *(_DWORD *)v6 = 1163349060;
    *(_DWORD *)(v6 + 3) = 826494533;
    *(_OWORD *)(v6 + 7) = bytes;
    v7 = objc_retain(v5);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
