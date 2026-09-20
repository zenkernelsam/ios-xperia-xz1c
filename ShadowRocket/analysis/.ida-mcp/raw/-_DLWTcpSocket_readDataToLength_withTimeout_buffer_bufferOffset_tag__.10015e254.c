// -[DLWTcpSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:] @ 0x10015e254
void __cdecl -[DLWTcpSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        DLWTcpSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  id v12; // x19
  int v13; // w0
  DLWMuxSocket *v14; // x0
  DLWLwipSocket *v15; // x24
  DLWMuxSocket *v16; // x23

  v12 = objc_retain(a5);
  if ( !-[DLWTcpSocket isClosedForIO](self, "isClosedForIO") )
  {
    v13 = -[DLWTcpSocket type](self, "type");
    if ( v13 <= 2 )
    {
      if ( v13 == 1 )
      {
        -[DLWTcpSocket nw_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:](
          self,
          "nw_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:",
          a3,
          v12,
          a6,
          a3,
          a7,
          a4);
        goto LABEL_15;
      }
      if ( v13 == 2 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_14:
        v16 = v14;
        -[DLWMuxSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
          v14,
          "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
          a3,
          v12,
          a6,
          a7,
          a4);
        objc_release(v16);
        goto LABEL_15;
      }
    }
    else
    {
      if ( v13 != 3 )
      {
        if ( v13 == 4 )
        {
          v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
          goto LABEL_14;
        }
        if ( v13 == 5 )
        {
          -[DLWTcpSocket tun_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:](
            self,
            "tun_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:",
            a3,
            v12,
            a6,
            a3,
            a7,
            a4);
          goto LABEL_15;
        }
        goto LABEL_12;
      }
      v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      objc_release(v15);
      if ( v15 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
        goto LABEL_14;
      }
    }
LABEL_12:
    v14 = (DLWMuxSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
    goto LABEL_14;
  }
LABEL_15:
  objc_release(v12);
}
