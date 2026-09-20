// -[DLWProxyTunnel reloadSettings] @ 0x1000af730 size=0x344
void __cdecl -[DLWProxyTunnel reloadSettings](DLWProxyTunnel *self, SEL a2)
{
  id v3; // x19
  void *v4; // x23
  void *v5; // x21
  void *v6; // x22
  NSString *v7; // x23
  NSData *v8; // x24
  NSString *v9; // x25
  void *v10; // x24
  void *v11; // x25
  NSMutableData *v12; // x26
  unsigned __int8 v13; // [xsp+1Eh] [xbp-52h] BYREF
  unsigned __int8 v14; // [xsp+1Fh] [xbp-51h] BYREF

  self->config = 0;
  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  if ( (unsigned int)objc_msgSend(v3, "supportsHTTPProxy") )
    self->config |= 0x40u;
  if ( (unsigned int)objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ProxyShareMitmEnabled")) )
    self->config |= 4u;
  if ( (unsigned int)objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ProxyShareEnabled")) )
    self->config |= 0x30u;
  if ( (unsigned int)objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.DebugHTTPEnabled")) )
    self->config |= 0x68u;
  v4 = objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ProxyShareAuthentication"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ProxyShareUser")));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ProxySharePassword")));
  -[DLWProxyTunnel setProxyShareAuthentication:](self, "setProxyShareAuthentication:", v4);
  if ( (_DWORD)v4 && objc_msgSend(v5, "length") && objc_msgSend(v6, "length") )
  {
    -[DLWProxyTunnel setProxyShareUser:](self, "setProxyShareUser:", v5);
    -[DLWProxyTunnel setProxySharePassword:](self, "setProxySharePassword:", v6);
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v5, v6));
    v8 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v7, "dataUsingEncoding:", 4));
    v9 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v8, "base64EncodedStringWithOptions:", 0));
    -[DLWProxyTunnel setProxyShareCredentialToken:](self, "setProxyShareCredentialToken:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dataUsingEncoding:", 4));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dataUsingEncoding:", 4));
    if ( (unsigned __int64)objc_msgSend(v10, "length") > 0xFF || (unsigned __int64)objc_msgSend(v11, "length") > 0xFF )
    {
      -[DLWProxyTunnel setProxyShareSocks5CredentialToken:](self, "setProxyShareSocks5CredentialToken:", 0);
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSMutableData dataWithCapacity:](
                &OBJC_CLASS___NSMutableData,
                "dataWithCapacity:",
                (char *)objc_msgSend(v11, "length") + (_QWORD)objc_msgSend(v10, "length") + 2));
      v14 = (unsigned __int8)objc_msgSend(v10, "length");
      v13 = (unsigned __int8)objc_msgSend(v11, "length");
      -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &v14, 1);
      -[NSMutableData appendData:](v12, "appendData:", v10);
      -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &v13, 1);
      -[NSMutableData appendData:](v12, "appendData:", v11);
      -[DLWProxyTunnel setProxyShareSocks5CredentialToken:](self, "setProxyShareSocks5CredentialToken:", v12);
      objc_release(v12);
    }
    objc_release(v11);
    objc_release(v10);
    objc_release(v7);
  }
  else
  {
    -[DLWProxyTunnel setProxyShareUser:](self, "setProxyShareUser:", 0);
    -[DLWProxyTunnel setProxySharePassword:](self, "setProxySharePassword:", 0);
    -[DLWProxyTunnel setProxyShareCredentialToken:](self, "setProxyShareCredentialToken:", 0);
    -[DLWProxyTunnel setProxyShareSocks5CredentialToken:](self, "setProxyShareSocks5CredentialToken:", 0);
  }
  objc_release(v6);
  objc_release(v5);
  objc_release(v3);
}