// -[DLWTcpSocket setServer:] @ 0x10015aad0
void __cdecl -[DLWTcpSocket setServer:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v5; // x19
  void *v6; // x21

  v5 = objc_retain(a3);
  objc_storeStrong((id *)&self->_server, a3);
  if ( v5 && self->_innerSocket )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "fragment"));
    if ( objc_msgSend(v6, "count") )
      -[GCDAsyncSocket setFragment:](self->_innerSocket, "setFragment:", v6);
    objc_release(v6);
  }
  objc_release(v5);
}
