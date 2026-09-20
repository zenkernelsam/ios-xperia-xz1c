// -[DLWLoggingManager initWithType:] @ 0x1001b2b08
DLWLoggingManager *__cdecl -[DLWLoggingManager initWithType:](DLWLoggingManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLoggingManager *v5; // x0
  DLWLoggingManager *v6; // x20
  id v7; // x21
  unsigned int v8; // w22
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWLoggingManager;
  v5 = -[DLWLoggingManager init](&v10, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWLoggingManager setType:](v5, "setType:", v4);
    if ( (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("proxy")) )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      v8 = (unsigned int)objc_msgSend(v7, "boolForKey:", CFSTR("group.com.liguangming.AutoDeleteLogEnabled"));
      objc_release(v7);
      if ( v8 )
        -[DLWLoggingManager autoDeleteLog](v6, "autoDeleteLog");
    }
  }
  objc_release(v4);
  return v6;
}
