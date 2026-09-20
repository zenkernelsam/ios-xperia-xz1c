// -[DLWStreamRelaySocket initWithServer:socketId:delegate:queue:] @ 0x1000f9e90
DLWStreamRelaySocket *__cdecl -[DLWStreamRelaySocket initWithServer:socketId:delegate:queue:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  DLWStreamRelaySocket *v11; // x0
  DLWStreamRelaySocket *v12; // x20
  DLWServer *v13; // x22
  DLWBackend *v14; // x21
  DLWBackend *v15; // x21
  DLWLogger *v16; // x21
  NSString *v17; // x22
  DLWServer *v18; // x23
  id v19; // x24
  DLWBackend *v20; // x21
  objc_super v22; // [xsp+10h] [xbp-40h] BYREF

  v10 = objc_retain(a3);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWStreamRelaySocket;
  v11 = -[DLWRelaySocket initWithSocketId:delegate:queue:](&v22, "initWithSocketId:delegate:queue:", a4, a5, a6);
  v12 = v11;
  if ( v11 )
  {
    -[DLWRelaySocket setServer:](v11, "setServer:", v10);
    -[DLWStreamRelaySocket setupStreamRelaySocket](v12, "setupStreamRelaySocket");
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](v12, "server"));
    v14 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v13,
              0,
              v12));
    -[DLWStreamRelaySocket setBackend:](v12, "setBackend:", v14);
    objc_release(v14);
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](v12, "backend"));
    LODWORD(v13) = -[DLWBackend usesUDPTransport](v15, "usesUDPTransport");
    objc_release(v15);
    if ( (_DWORD)v13 )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](v12, "socketId"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](v12, "server"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v18, "localizedDescription"));
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          1,
          CFSTR("stream relay socket <%@> unsupported udp transport server => %@"),
          v17,
          v19);
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
        objc_release(v16);
      }
      v20 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](v12, "backend"));
      -[DLWBackend setDelegate:](v20, "setDelegate:", 0);
      objc_release(v20);
      -[DLWStreamRelaySocket setBackend:](v12, "setBackend:", 0);
    }
  }
  objc_release(v10);
  return v12;
}
