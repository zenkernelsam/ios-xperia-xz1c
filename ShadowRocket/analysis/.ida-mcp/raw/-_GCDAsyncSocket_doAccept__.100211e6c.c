// -[GCDAsyncSocket doAccept:] @ 0x100211e6c
bool __cdecl -[GCDAsyncSocket doAccept:](GCDAsyncSocket *self, SEL a2, int a3)
{
  int v4; // w0
  int v5; // w20
  NSData *v6; // x21
  int v7; // w24
  int v8; // w0
  int v9; // w0
  id WeakRetained; // x22
  NSObject *delegateQueue; // x23
  id v12; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-F8h] BYREF
  id v15; // [xsp+30h] [xbp-D0h]
  id v16; // [xsp+38h] [xbp-C8h]
  int v17; // [xsp+40h] [xbp-C0h]
  int v18; // [xsp+44h] [xbp-BCh]
  socklen_t v19; // [xsp+48h] [xbp-B8h] BYREF
  sockaddr v20; // [xsp+4Ch] [xbp-B4h] BYREF

  if ( self->socket4FD == a3 )
  {
    v19 = 16;
    v4 = accept(a3, &v20, &v19);
    if ( v4 != -1 )
    {
      v5 = v4;
      v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v20, v19));
      v7 = 0;
      goto LABEL_9;
    }
    return 0;
  }
  if ( self->socket6FD == a3 )
  {
    v19 = 28;
    v8 = accept(a3, &v20, &v19);
    if ( v8 == -1 )
      return 0;
    v5 = v8;
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v20, v19));
    v7 = 1;
  }
  else
  {
    v19 = 106;
    v9 = accept(a3, &v20, &v19);
    if ( v9 == -1 )
      return 0;
    v5 = v9;
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v20, v19));
    v7 = 2;
  }
LABEL_9:
  if ( fcntl(v5, 4, 4) == -1 )
  {
    close(v5);
    objc_release(v6);
    return 0;
  }
  *(_DWORD *)&v20.sa_len = 1;
  setsockopt(v5, 0xFFFF, 4130, &v20, 4u);
  if ( self->delegateQueue )
  {
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1002120B8;
    block[3] = &unk_1007188F0;
    block[4] = self;
    v15 = WeakRetained;
    v16 = objc_retain(v6);
    v17 = v7;
    v18 = v5;
    v12 = objc_retain(WeakRetained);
    dispatch_async(delegateQueue, block);
    objc_release(v16);
    objc_release(v15);
    objc_release(v12);
  }
  objc_release(v6);
  return 1;
}
