// -[DLWMieruSession deliverBufferedPacketsForStream:] @ 0x10009fce4 size=0x184
void __cdecl -[DLWMieruSession deliverBufferedPacketsForStream:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSNumber *v5; // x22
  void *v6; // x24
  void *v7; // x23
  void *v8; // x24
  const char *v9; // x1
  void *v10; // x24
  void *v11; // x25
  void *v12; // x24
  void *v13; // x0
  objc_super v14; // [xsp+8h] [xbp-78h] BYREF
  _BYTE v15[8]; // [xsp+18h] [xbp-68h] BYREF
  int v16; // [xsp+20h] [xbp-60h]

  v4 = objc_retain(a3);
  while ( 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithUnsignedInt:](
             &OBJC_CLASS___NSNumber,
             "numberWithUnsignedInt:",
             objc_msgSend(v4, "nextRecvSeq")));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "recvBuffer"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v5));
    objc_release(v6);
    if ( !v7 )
      break;
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "recvBuffer"));
    objc_msgSend(v8, "removeObjectForKey:", v5);
    objc_release(v8);
    objc_msgSend_meta(v15, v7, v9);
    objc_msgSend(v4, "setNextRecvSeq:", (unsigned int)(v16 + 1));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "payload"));
    v11 = objc_msgSend(v10, "length");
    objc_release(v10);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "payload"));
      v13 = objc_msgSend(v4, "streamId");
      v14.receiver = self;
      v14.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
      -[DLWMuxWindowSession notifyDidReceiveData:streamId:](&v14, "notifyDidReceiveData:streamId:", v12, v13);
      objc_release(v12);
    }
    objc_release(v7);
    objc_release(v5);
  }
  objc_release(v5);
  objc_release(v4);
}