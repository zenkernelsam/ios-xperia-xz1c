// -[DLWDohSocket writeTCPData:] @ 0x1001a75c0 size=0x1a0
void __cdecl -[DLWDohSocket writeTCPData:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x21
  unsigned int v6; // w22
  NSMutableArray *v7; // x20
  void *v8; // x0
  NSMutableArray *v9; // x21
  DLWChainSocket *v10; // x21
  DLWChainSocket *v11; // x21
  OS_dispatch_queue *v12; // x22
  OS_dispatch_queue *v13; // x23
  DLWChainSocket *v14; // x21
  DLWDNSServer *v15; // x21

  v4 = objc_retain(a3);
  if ( -[DLWDNSBaseSocket pending](self, "pending") || (self->flags & 0x20) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    -[NSMutableArray addObject:](v7, "addObject:", v4);
    v8 = v7;
LABEL_6:
    objc_release(v8);
    goto LABEL_7;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  v6 = -[DLWChainSocket isConnected](v5, "isConnected");
  objc_release(v5);
  if ( !v6 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    -[NSMutableArray addObject:](v9, "addObject:", v4);
    objc_release(v9);
    self->flags &= 0xFFFFFDBF;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    objc_release(v10);
    if ( !v10 )
    {
      v11 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v14 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
              v11,
              "initWithDelegate:delegateQueue:socketQueue:",
              self,
              v12,
              v13);
      -[DLWDobSocket setSocket:](self, "setSocket:", v14);
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWDohSocket connectWithServer:](self, "connectWithServer:", v15);
    v8 = v15;
    goto LABEL_6;
  }
  -[DLWDohSocket submitRequest:](self, "submitRequest:", v4);
LABEL_7:
  objc_release(v4);
}