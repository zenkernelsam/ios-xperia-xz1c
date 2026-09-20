// -[DLWServerManager lockArrtibuteNotifyTarget] @ 0x100071c70
void __cdecl -[DLWServerManager lockArrtibuteNotifyTarget](DLWServerManager *self, SEL a2)
{
  unsigned int v3; // w20
  unsigned int v4; // w21
  NSString *v5; // x22
  NSData *v6; // x21
  int v7; // w8
  void *v8; // x22
  id v9; // x23
  id v10; // x24
  unsigned __int8 v11; // [xsp+Fh] [xbp-31h] BYREF

  v11 = 0;
  os_unfair_lock_lock(&self->_lock);
  v3 = -[DLWServerManager isSelfModified](self, "isSelfModified");
  -[DLWServerManager setIsSelfModified:](self, "setIsSelfModified:", 0);
  v4 = -[DLWServerManager silentOnce](self, "silentOnce");
  -[DLWServerManager setSilentOnce:](self, "setSilentOnce:", 0);
  if ( v4 )
  {
    os_unfair_lock_unlock(&self->_lock);
    -[DLWServerManager _sendNotification](self, "_sendNotification");
    return;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager metaPath](self, "metaPath"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithContentsOfFile:](&OBJC_CLASS___NSData, "dataWithContentsOfFile:", v5));
  objc_release(v5);
  if ( !v6 || !-[NSData length](v6, "length") )
    goto LABEL_8;
  -[NSData getBytes:length:](v6, "getBytes:length:", &v11, 1);
  v7 = v11;
  if ( v11 == 2 )
  {
    if ( -[NSData length](v6, "length") >= 2 )
    {
      v8 = objc_msgSend(
             objc_alloc((Class)&OBJC_CLASS___NSString),
             "initWithBytes:length:encoding:",
             (char *)-[NSData bytes](objc_retainAutorelease(v6), "bytes") + 1,
             (char *)-[NSData length](v6, "length") - 1,
             4);
LABEL_9:
      v7 = v11;
      goto LABEL_10;
    }
LABEL_8:
    v8 = 0;
    goto LABEL_9;
  }
  v8 = 0;
LABEL_10:
  if ( ((v7 == 1) & (unsigned __int8)v3) != 0 )
  {
LABEL_13:
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServerManager block](self, "block"));
    goto LABEL_15;
  }
  if ( v7 == 2 )
  {
    objc_storeStrong((id *)&qword_100801478, v8);
    goto LABEL_13;
  }
  v9 = 0;
  v10 = 0;
LABEL_15:
  os_unfair_lock_unlock(&self->_lock);
  if ( v11 != 2 )
  {
    if ( v11 != 1 )
    {
      -[DLWServerManager _sendNotification](self, "_sendNotification");
      goto LABEL_22;
    }
    if ( !v3 )
    {
      -[DLWServerManager _asyncReadAllServers](self, "_asyncReadAllServers");
      goto LABEL_22;
    }
  }
  -[DLWServerManager _performServerChangeWithServer:block:](self, "_performServerChangeWithServer:block:", v9, v10);
LABEL_22:
  objc_release(v6);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
