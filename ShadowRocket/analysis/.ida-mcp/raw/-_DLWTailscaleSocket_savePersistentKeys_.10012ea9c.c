// -[DLWTailscaleSocket savePersistentKeys] @ 0x10012ea9c
void __cdecl -[DLWTailscaleSocket savePersistentKeys](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableData *v3; // x19
  id v4; // x20
  NSFileManager *v5; // x22
  void *v6; // x23
  id v7; // x21
  DLWLogger *v8; // x22
  void *v9; // x23
  unsigned __int8 v10; // w23
  id v11; // x22
  DLWLogger *v12; // x21
  void *v13; // x23
  id v14; // [xsp+10h] [xbp-40h] BYREF
  id v15; // [xsp+18h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 128));
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &self->_keys, 32);
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", self->_keys.machine_public, 32);
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", self->_keys.node_private, 32);
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", self->_keys.node_public, 32);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket persistentKeysURL](self, "persistentKeysURL"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "URLByDeletingLastPathComponent"));
  v15 = 0;
  -[NSFileManager createDirectoryAtURL:withIntermediateDirectories:attributes:error:](
    v5,
    "createDirectoryAtURL:withIntermediateDirectories:attributes:error:",
    v6,
    1,
    0,
    &v15);
  v7 = objc_retain(v15);
  objc_release(v6);
  objc_release(v5);
  if ( v7 && byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    -[DLWLogger log:format:](v8, "log:format:", 1, CFSTR("tailscale: failed to create keys directory: %@"), v9);
    objc_release(v9);
    objc_release(v8);
  }
  v14 = v7;
  v10 = (unsigned __int8)-[NSMutableData writeToURL:options:error:](v3, "writeToURL:options:error:", v4, 1, &v14);
  v11 = objc_retain(v14);
  objc_release(v7);
  if ( (v10 & 1) == 0 && byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "localizedDescription"));
    -[DLWLogger log:format:](v12, "log:format:", 1, CFSTR("tailscale: failed to save persistent keys: %@"), v13);
    objc_release(v13);
    objc_release(v12);
  }
  objc_release(v11);
  objc_release(v4);
  objc_release(v3);
}
