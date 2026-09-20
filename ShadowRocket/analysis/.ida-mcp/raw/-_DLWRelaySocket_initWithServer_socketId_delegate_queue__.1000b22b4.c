// -[DLWRelaySocket initWithServer:socketId:delegate:queue:] @ 0x1000b22b4
DLWRelaySocket *__cdecl -[DLWRelaySocket initWithServer:socketId:delegate:queue:](
        DLWRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  DLWRelaySocket *v11; // x0
  DLWRelaySocket *v12; // x20
  DLWRelay *v13; // x21
  void *v14; // x0
  void *v15; // x21
  void *v16; // x22

  v10 = objc_retain(a3);
  v11 = -[DLWRelaySocket initWithSocketId:delegate:queue:](self, "initWithSocketId:delegate:queue:", a4, a5, a6);
  v12 = v11;
  if ( v11 )
  {
    -[DLWRelaySocket setServer:](v11, "setServer:", v10);
    if ( !(unsigned int)objc_msgSend(v10, "uot") )
    {
      if ( (unsigned int)objc_msgSend(v10, "supportsOverUdp") )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWRelay relayWithServer:](&OBJC_CLASS___DLWRelay, "relayWithServer:", v10));
        -[DLWRelaySocket setRelay:](v12, "setRelay:", v13);
        objc_release(v13);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "forward"));
        if ( v14 )
        {
          v15 = v14;
          -[DLWRelaySocket setLast:](v12, "setLast:", v10);
          while ( (unsigned int)objc_msgSend(v15, "supportsRelay") )
          {
            if ( ((unsigned int)objc_msgSend(v15, "supportsOverUdp") & 1) == 0 )
            {
              -[DLWRelaySocket setServer:](v12, "setServer:", v15);
              break;
            }
            -[DLWRelaySocket setLast:](v12, "setLast:", v15);
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "forward"));
            objc_release(v15);
            v15 = v16;
            if ( !v16 )
              break;
          }
          objc_release(v15);
        }
      }
    }
  }
  objc_release(v10);
  return v12;
}
