// -[DLWTcpSocket startTLS:] @ 0x10015e028
void __cdecl -[DLWTcpSocket startTLS:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w0
  DLWLwipSocket *v6; // x0
  DLWLwipSocket *v7; // x21
  DLWLwipSocket *v8; // x20

  v4 = objc_retain(a3);
  v5 = -[DLWTcpSocket type](self, "type");
  if ( v5 - 1 >= 2 )
  {
    if ( v5 == 3 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      objc_release(v7);
      if ( v7 )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
        goto LABEL_8;
      }
    }
    else if ( v5 == 4 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
LABEL_8:
      v8 = v6;
      -[DLWLwipSocket startTLS:](v6, "startTLS:", v4);
      objc_release(v8);
      goto LABEL_9;
    }
    v6 = (DLWLwipSocket *)objc_retainAutoreleasedReturnValue(-[DLWTcpSocket ensureInnerSocket](self, "ensureInnerSocket"));
    goto LABEL_8;
  }
LABEL_9:
  objc_release(v4);
}
