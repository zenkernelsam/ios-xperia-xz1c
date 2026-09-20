// -[DLWMuxConnection initWithSessionDelegate:socketDelegate:streamId:] @ 0x100019558 size=0xa0
DLWMuxConnection *__cdecl -[DLWMuxConnection initWithSessionDelegate:socketDelegate:streamId:](
        DLWMuxConnection *self,
        SEL a2,
        id a3,
        id a4,
        unsigned int a5)
{
  id v8; // x20
  id v9; // x21
  DLWMuxConnection *v10; // x0
  DLWMuxConnection *v11; // x22
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWMuxConnection;
  v10 = -[DLWMuxConnection init](&v13, "init");
  v11 = v10;
  if ( v10 )
  {
    objc_storeWeak((id *)&v10->_sessionDelegate, v8);
    objc_storeWeak((id *)&v11->_socketDelegate, v9);
    v11->_streamId = a5;
  }
  objc_release(v9);
  objc_release(v8);
  return v11;
}