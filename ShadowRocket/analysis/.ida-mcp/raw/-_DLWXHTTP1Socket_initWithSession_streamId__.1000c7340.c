// -[DLWXHTTP1Socket initWithSession:streamId:] @ 0x1000c7340 size=0xfc
// local variable allocation has failed, the output may be wrong!
DLWXHTTP1Socket *__cdecl -[DLWXHTTP1Socket initWithSession:streamId:](
        DLWXHTTP1Socket *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWXHTTP1Socket *v7; // x20
  void *v8; // x21
  void *v9; // x22
  __int64 v10; // x1
  __int64 v11; // x0
  NSMutableArray *writeQueue; // x8
  objc_super v14; // [xsp+0h] [xbp-30h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWXHTTP1Socket;
  v7 = -[DLWXHTTPSocket initWithSession:streamId:](&v14, "initWithSession:streamId:", v6, v4);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "config"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "generateSessionId"));
    -[DLWXHTTP1Socket setUuid:](v7, "setUuid:", v9);
    objc_release(v9);
    objc_release(v8);
    llhttp_init(&v7->parser, 2, &unk_10071AB80);
    v7->parser.data = v7;
    v11 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v10);
    writeQueue = v7->writeQueue;
    v7->writeQueue = (NSMutableArray *)v11;
    objc_release(writeQueue);
  }
  objc_release(v6);
  return v7;
}