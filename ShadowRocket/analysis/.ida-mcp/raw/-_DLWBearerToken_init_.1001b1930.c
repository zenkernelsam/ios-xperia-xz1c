// -[DLWBearerToken init] @ 0x1001b1930
DLWBearerToken *__cdecl -[DLWBearerToken init](DLWBearerToken *self, SEL a2)
{
  DLWBearerToken *v2; // x0
  DLWBearerToken *v3; // x19
  objc_class *v4; // x0
  NSString *v5; // x20
  id v6; // x22
  NSData *v7; // x21
  NSData *v8; // x22
  id v9; // x21
  objc_super v11; // [xsp+0h] [xbp-40h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWBearerToken;
  v2 = -[DLWBearerToken init](&v11, "init");
  v3 = v2;
  if ( v2 )
  {
    v4 = (objc_class *)objc_opt_class(v2);
    v5 = objc_retainAutoreleasedReturnValue(NSStringFromClass(v4));
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dataForKey:", v5));
    objc_release(v6);
    if ( (void *)-[NSData length](v7, "length") == (void *)20 )
    {
      -[NSData getBytes:length:](v7, "getBytes:length:", v3->_signKey, 20);
    }
    else
    {
      arc4random_buf(v3->_signKey, 0x14u);
      v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v3->_signKey, 20));
      objc_release(v7);
      v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      objc_msgSend(v9, "setObject:forKey:", v8, v5);
      objc_release(v9);
      v7 = v8;
    }
    objc_release(v7);
    objc_release(v5);
  }
  return v3;
}
