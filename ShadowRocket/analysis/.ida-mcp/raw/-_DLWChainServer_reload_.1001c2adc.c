// -[DLWChainServer reload] @ 0x1001c2adc
void __cdecl -[DLWChainServer reload](DLWChainServer *self, SEL a2)
{
  id v3; // x19
  void *v4; // x20
  void *v5; // x22
  void *v6; // x23
  void *v7; // x24
  void *v8; // x25
  id v9; // x26
  id v10; // x26
  id v11; // x27
  void *v12; // x26

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  -[DLWChainServer setEnabled:](
    self,
    "setEnabled:",
    objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ChainProxyEnabled")));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ChainProxyAddress")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("group.com.liguangming.ChainProxyPort")));
  -[DLWChainServer setAuth:](self, "setAuth:", &stru_100735290);
  -[DLWChainServer setSocks5:](self, "setSocks5:", 0);
  -[DLWChainServer setHasAuth:](self, "setHasAuth:", 0);
  if ( (unsigned int)objc_msgSend(v5, "intValue") && objc_msgSend(v4, "length") )
  {
    -[DLWChainServer setHost:](self, "setHost:", v4);
    -[DLWChainServer setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v5, "intValue"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ChainProxyType")));
    -[DLWChainServer setSocks5:](self, "setSocks5:", objc_msgSend(v6, "isEqualToString:", CFSTR("SOCKS5")));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ChainProxyUser")));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.ChainProxyPassword")));
    if ( objc_msgSend(v7, "length") )
    {
      if ( objc_msgSend(v8, "length") )
      {
        -[DLWChainServer setHasAuth:](self, "setHasAuth:", 1);
        v9 = objc_retainAutoreleasedReturnValue(-[DLWChainServer buildAuthWithUser:password:](self, "buildAuthWithUser:password:", v7, v8));
        -[DLWChainServer setAuth:](self, "setAuth:", v9);
        objc_release(v9);
        if ( !-[DLWChainServer isSocks5](self, "isSocks5") )
        {
          v10 = objc_alloc((Class)&OBJC_CLASS___NSString);
          v11 = objc_retainAutoreleasedReturnValue(-[DLWChainServer auth](self, "auth"));
          v12 = objc_msgSend(v10, "initWithData:encoding:", v11, 4);
          -[DLWChainServer setAuth:](self, "setAuth:", v12);
          objc_release(v12);
          objc_release(v11);
        }
      }
    }
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
  }
  else
  {
    -[DLWChainServer setEnabled:](self, "setEnabled:", 0);
  }
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
}
