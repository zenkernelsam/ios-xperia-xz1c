// -[DLWTailscaleSocket resetPersistentKeysIfRequested] @ 0x10012e84c
bool __cdecl -[DLWTailscaleSocket resetPersistentKeysIfRequested](DLWTailscaleSocket *self, SEL a2)
{
  id v3; // x19
  id v4; // x20
  NSFileManager *v5; // x23
  unsigned __int8 v6; // w24
  id v7; // x0
  void *v8; // x21
  bool v9; // w22
  void *v10; // x24
  DLWLogger *v11; // x22
  void *v12; // x23
  id v14; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  if ( (unsigned int)objc_msgSend(v3, "boolForKey:", CFSTR("DLWTailscaleResetIdentity")) )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket persistentKeysURL](self, "persistentKeysURL"));
    v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v14 = 0;
    v6 = -[NSFileManager removeItemAtURL:error:](v5, "removeItemAtURL:error:", v4, &v14);
    v7 = objc_retain(v14);
    v8 = v7;
    if ( (v6 & 1) != 0 )
    {
      objc_release(v5);
    }
    else
    {
      v10 = objc_msgSend(v7, "code");
      objc_release(v5);
      if ( v10 != (void *)4 )
      {
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "localizedDescription"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            1,
            CFSTR("tailscale: failed to reset persistent identity: %@"),
            v12);
          objc_release(v12);
          objc_release(v11);
        }
        v9 = 0;
        goto LABEL_10;
      }
    }
    objc_msgSend(v3, "removeObjectForKey:", CFSTR("DLWTailscaleResetIdentity"));
    objc_msgSend(v3, "synchronize");
    v9 = 1;
LABEL_10:
    objc_release(v8);
    objc_release(v4);
    goto LABEL_11;
  }
  v9 = 0;
LABEL_11:
  objc_release(v3);
  return v9;
}
