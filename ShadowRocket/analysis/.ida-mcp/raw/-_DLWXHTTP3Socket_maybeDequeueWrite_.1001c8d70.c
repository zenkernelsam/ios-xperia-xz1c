// -[DLWXHTTP3Socket maybeDequeueWrite] @ 0x1001c8d70
void __cdecl -[DLWXHTTP3Socket maybeDequeueWrite](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTPWritePacket *v3; // x0
  DLWXHTTPWritePacket *currentWrite; // x8
  DLWDispatchUDPSocket *v5; // x20

  if ( self->currentWrite )
    goto LABEL_5;
  if ( -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = (DLWXHTTPWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
    currentWrite = self->currentWrite;
    self->currentWrite = v3;
    objc_release(currentWrite);
  }
  if ( self->currentWrite )
  {
LABEL_5:
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWXHTTP3Socket doWriteDataWithSocket:](self, "doWriteDataWithSocket:", v5);
    objc_release(v5);
  }
  else
  {
    -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
  }
}
