// -[DLWTcpSocket writeData:withTimeout:tag:] @ 0x10015e3c0
void __cdecl -[DLWTcpSocket writeData:withTimeout:tag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x19
  int v9; // w0
  DLWMuxSocket *v10; // x0
  DLWLwipSocket *v11; // x22
  DLWMuxSocket *v12; // x21

  v8 = objc_retain(a3);
  if ( !-[DLWTcpSocket isClosedForIO](self, "isClosedForIO") )
  {
    v9 = -[DLWTcpSocket type](self, "type");
    if ( v9 <= 2 )
    {
      if ( v9 == 1 )
      {
        -[DLWTcpSocket nw_writeData:withTimeout:tag:](self, "nw_writeData:withTimeout:tag:", v8, a5, a4);
        goto LABEL_15;
      }
      if ( v9 == 2 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_14:
        v12 = v10;
        -[DLWMuxSocket writeData:withTimeout:tag:](v10, "writeData:withTimeout:tag:", v8, a5, a4);
        objc_release(v12);
        goto LABEL_15;
      }
    }
    else
    {
      if ( v9 != 3 )
      {
        if ( v9 == 4 )
        {
          v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
          goto LABEL_14;
        }
        if ( v9 == 5 )
        {
          -[DLWTcpSocket tun_writeData:withTimeout:tag:](self, "tun_writeData:withTimeout:tag:", v8, a5, a4);
          goto LABEL_15;
        }
        goto LABEL_12;
      }
      v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      objc_release(v11);
      if ( v11 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
        goto LABEL_14;
      }
    }
LABEL_12:
    v10 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
    goto LABEL_14;
  }
LABEL_15:
  objc_release(v8);
}
