// -[DLWMieruSession tcpSocketDidDisconnect:withError:] @ 0x1000a07e0 size=0xf0
void __cdecl -[DLWMieruSession tcpSocketDidDisconnect:withError:](DLWMieruSession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWChainSocket *v8; // x22
  DLWChainSocket *v9; // x22
  DLWChainSocket *v10; // x22
  void *v11; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !-[DLWMieruSession closed](self, "closed") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v9, "setDelegate:", 0);
      objc_release(v9);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
      -[DLWChainSocket removeSocket:](v10, "removeSocket:", v6);
      objc_release(v10);
      -[DLWMieruSession setSocket:](self, "setSocket:", 0);
    }
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    -[DLWMieruSession closeWithReason:](self, "closeWithReason:", v11);
    objc_release(v11);
  }
  objc_release(v7);
  objc_release(v6);
}