// -[DLWWireguardSocket parseObfsParam] @ 0x10002d1f8
void __cdecl -[DLWWireguardSocket parseObfsParam](DLWWireguardSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x19
  DLWServer *v5; // x21
  NSString *v6; // x22
  unsigned int v7; // w23
  DLWLogger *v8; // x21
  NSString *v9; // x22
  DLWServer *v10; // x23
  NSString *v11; // x24
  DLWServer *v12; // x21
  NSString *v13; // x22
  unsigned int v14; // w23
  DLWAmneziaWGObfuscator *v15; // x0
  DLWAmneziaWGObfuscator *awg; // x8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](v3, "obfsParam"));
  objc_release(v3);
  if ( -[NSString length](v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v5, "obfs"));
    v7 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("xt_wgobfs"));
    objc_release(v6);
    objc_release(v5);
    if ( v7 )
    {
      self->wgobfs = (unsigned int)wgobfs_init_key(
                                     -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String"),
                                     self->chacha_key) != 0;
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v10, "obfs"));
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          3,
          CFSTR("wireguard <%@> set obfs => %@ wgobfs => %d"),
          v9,
          v11,
          self->wgobfs);
LABEL_8:
        objc_release(v11);
        objc_release(v10);
        objc_release(v9);
        objc_release(v8);
      }
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v12, "obfs"));
      v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("amneziawg"));
      objc_release(v13);
      objc_release(v12);
      if ( v14 )
      {
        v15 = -[DLWAmneziaWGObfuscator initWithString:](
                objc_alloc(&OBJC_CLASS___DLWAmneziaWGObfuscator),
                "initWithString:",
                v4);
        awg = self->awg;
        self->awg = v15;
        objc_release(awg);
        if ( byte_100804E10 == 1 )
        {
          v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v10, "obfs"));
          -[DLWLogger log:format:](
            v8,
            "log:format:",
            3,
            CFSTR("wireguard <%@> set obfs => %@ enable => %d"),
            v9,
            v11,
            self->awg != 0);
          goto LABEL_8;
        }
      }
    }
  }
  objc_release(v4);
}
