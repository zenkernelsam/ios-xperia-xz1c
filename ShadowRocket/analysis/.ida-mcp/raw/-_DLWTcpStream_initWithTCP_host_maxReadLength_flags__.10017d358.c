// -[DLWTcpStream initWithTCP:host:maxReadLength:flags:] @ 0x10017d358
// local variable allocation has failed, the output may be wrong!
DLWTcpStream *__cdecl -[DLWTcpStream initWithTCP:host:maxReadLength:flags:](
        DLWTcpStream *self,
        SEL a2,
        tcp_pcb *a3,
        id a4,
        unsigned __int64 a5,
        unsigned int a6)
{
  __int64 v6; // x22
  id v10; // x19
  DLWTcpStream *v11; // x0
  DLWTcpStream *v12; // x20
  id v13; // x21
  DLWChainSocket *v14; // x21
  OS_dispatch_queue *v15; // x22
  OS_dispatch_queue *v16; // x23
  DLWChainSocket *v17; // x21
  objc_super v19; // [xsp+0h] [xbp-40h] BYREF

  v6 = *(_QWORD *)&a6;
  v10 = objc_retain(a4);
  v19.receiver = self;
  v19.super_class = (Class)&OBJC_CLASS___DLWTcpStream;
  v11 = -[DLWScriptStream init](&v19, "init");
  v12 = v11;
  if ( v11 )
  {
    -[DLWScriptStream setIsTcpStream:](v11, "setIsTcpStream:", 1);
    -[DLWTcpStream setPcb:](v12, "setPcb:", a3);
    -[DLWScriptStream setPort:](v12, "setPort:", a3->var11);
    -[DLWScriptStream setDestination:](v12, "setDestination:", v10);
    -[DLWBaseStream setFlags:](v12, "setFlags:", v6);
    v13 = objc_retainAutoreleasedReturnValue((id)sub_1000B81E8(-[DLWTcpStream setMaxReadLength:](v12, "setMaxReadLength:", a5)));
    -[DLWBaseStream setQueue:](v12, "setQueue:", v13);
    objc_release(v13);
    v14 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v12, "queue"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v12, "queue"));
    v17 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            v14,
            "initWithDelegate:delegateQueue:socketQueue:",
            v12,
            v15,
            v16);
    -[DLWBaseStream setRemote:](v12, "setRemote:", v17);
    objc_release(v17);
    objc_release(v16);
    objc_release(v15);
    tcp_arg(-[DLWTcpStream pcb](v12, "pcb"), v12);
    tcp_err(-[DLWTcpStream pcb](v12, "pcb"), sub_10017D500);
    tcp_recv(-[DLWTcpStream pcb](v12, "pcb"), sub_10017D510);
    tcp_sent(-[DLWTcpStream pcb](v12, "pcb"), sub_10017D5AC);
  }
  objc_release(v10);
  return v12;
}
