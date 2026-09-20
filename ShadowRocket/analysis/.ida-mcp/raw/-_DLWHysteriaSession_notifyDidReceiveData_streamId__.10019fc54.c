// -[DLWHysteriaSession notifyDidReceiveData:streamId:] @ 0x10019fc54 size=0x1b4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHysteriaSession notifyDidReceiveData:streamId:](
        DLWHysteriaSession *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x0
  void *v7; // x19
  unsigned int flags; // w8
  DLWLogger *v9; // x21
  NSString *v10; // x22
  unsigned int v11; // w8
  DLWLogger *v12; // x21
  NSString *v13; // x22
  objc_super v14; // [xsp+18h] [xbp-48h] BYREF
  unsigned __int8 v15; // [xsp+2Fh] [xbp-31h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = v6;
  flags = self->flags;
  if ( (flags & 0x4000) == 0 )
  {
    v14.receiver = self;
    v14.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
    -[DLWMuxWindowSession notifyDidReceiveData:streamId:](&v14, "notifyDidReceiveData:streamId:", v6, v4);
    goto LABEL_3;
  }
  self->flags = flags & 0xFFFFBFFF;
  if ( !objc_msgSend(v6, "length") )
  {
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v12, "log:format:", 1, CFSTR("hysteria session <%@> received empty server hello"), v13);
      objc_release(v13);
      objc_release(v12);
    }
    v11 = self->flags;
    goto LABEL_13;
  }
  v15 = 0;
  objc_msgSend(v7, "getBytes:range:", &v15, 0, 1);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v9,
      "log:format:",
      3,
      CFSTR("hysteria session <%@> receive server hello ok => %d"),
      v10,
      v15);
    objc_release(v10);
    objc_release(v9);
  }
  v11 = self->flags;
  if ( !v15 )
  {
LABEL_13:
    self->flags = v11 | 0x100;
    goto LABEL_3;
  }
  if ( (v11 & 1) == 0 )
  {
    self->flags = v11 | 1;
    -[DLWMuxWindowSession notifyDidHandshake](self, "notifyDidHandshake");
  }
LABEL_3:
  objc_release(v7);
}