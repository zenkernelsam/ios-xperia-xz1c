// -[DLWSSHSession initWithDelegate:address:server:queue:sessionId:] @ 0x1000e5220 size=0xcc
DLWSSHSession *__cdecl -[DLWSSHSession initWithDelegate:address:server:queue:sessionId:](
        DLWSSHSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  DLWSSHSession *v7; // x0
  __int64 v8; // x1
  DLWSSHSession *v9; // x19
  __int64 v10; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v12; // x1
  void *v13; // x20
  __int64 v14; // x1
  __int64 v15; // x0
  DLWUDPGWChannel *udpgw; // x8
  objc_super v18; // [xsp+0h] [xbp-20h] BYREF

  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWSSHSession;
  v7 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
         &v18,
         "initWithDelegate:address:server:queue:sessionId:",
         a3,
         a4,
         a5,
         a6,
         a7);
  v9 = v7;
  if ( v7 )
  {
    v7->socketFD = -1;
    v10 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v8);
    writeQueue = v9->writeQueue;
    v9->writeQueue = (NSMutableArray *)v10;
    objc_release(writeQueue);
    v13 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v12);
    -[DLWSSHSession setMap:](v9, "setMap:", v13);
    objc_release(v13);
    v15 = objc_opt_new(&OBJC_CLASS___DLWUDPGWChannel, v14);
    udpgw = v9->udpgw;
    v9->udpgw = (DLWUDPGWChannel *)v15;
    objc_release(udpgw);
    -[DLWSSHSession setupSocket](v9, "setupSocket");
  }
  return v9;
}