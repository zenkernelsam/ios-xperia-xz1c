// -[NSData dlw_decryptedNetworkData] @ 0x10000e4fc
id __cdecl -[NSData dlw_decryptedNetworkData](NSData *self, SEL a2)
{
  NSData *v3; // x19
  char *v5; // x20
  id v6; // x21

  if ( -[NSData length](self, "length") && -[NSData dlw_isEncryptedNetworkData](self, "dlw_isEncryptedNetworkData") )
  {
    if ( -[NSData length](self, "length") >= 0x18 )
    {
      v5 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
      v6 = objc_retainAutoreleasedReturnValue(-[NSData dlw_networkDataEncryptionKey](self, "dlw_networkDataEncryptionKey"));
      v3 = (NSData *)objc_retainAutoreleasedReturnValue(
                       -[NSData dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:](
                         self,
                         "dlw_cryptNetworkDataWithOperation:key:ivBytes:inputBytes:inputLength:outputPrefixLength:",
                         1,
                         v6,
                         v5 + 7,
                         v5 + 23,
                         (char *)-[NSData length](self, "length") - 23,
                         0));
      objc_release(v6);
    }
    else
    {
      v3 = 0;
    }
  }
  else
  {
    v3 = objc_retain(self);
  }
  return objc_autoreleaseReturnValue(v3);
}
