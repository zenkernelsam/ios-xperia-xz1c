// -[DLWOpenConnectSocket initWithServer:] @ 0x10011f214
DLWOpenConnectSocket *__cdecl -[DLWOpenConnectSocket initWithServer:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  DLWOpenConnectSocket *v3; // x19
  NSMutableData *v4; // x0
  NSMutableData *readBuffer; // x8
  void *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWOpenConnectSocket;
  v3 = -[DLWLowSocket initWithServer:](&v8, "initWithServer:", a3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    readBuffer = v3->readBuffer;
    v3->readBuffer = v4;
    objc_release(readBuffer);
    -[DLWOpenConnectSocket setSessionState:](v3, "setSessionState:", 0);
    -[DLWOpenConnectSocket setCstpKeepalive:](v3, "setCstpKeepalive:", 30);
    -[DLWOpenConnectSocket setCstpDPD:](v3, "setCstpDPD:", 30);
    -[DLWOpenConnectSocket setAuthPath:](v3, "setAuthPath:", CFSTR("/"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    -[DLWOpenConnectSocket setAuthCookies:](v3, "setAuthCookies:", v6);
    objc_release(v6);
  }
  return v3;
}
