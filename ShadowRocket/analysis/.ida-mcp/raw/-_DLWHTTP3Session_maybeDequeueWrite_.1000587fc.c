// -[DLWHTTP3Session maybeDequeueWrite] @ 0x1000587fc size=0xa8
void __cdecl -[DLWHTTP3Session maybeDequeueWrite](DLWHTTP3Session *self, SEL a2)
{
  DLWHTTP3WritePacket *v3; // x0
  DLWHTTP3WritePacket *currentWrite; // x8
  DLWDispatchUDPSocket *v5; // x20

  if ( self->currentWrite )
    goto LABEL_5;
  if ( -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = (DLWHTTP3WritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
    currentWrite = self->currentWrite;
    self->currentWrite = v3;
    objc_release(currentWrite);
  }
  if ( self->currentWrite )
  {
LABEL_5:
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWHTTP3Session doWriteDataWithSocket:](self, "doWriteDataWithSocket:", v5);
    objc_release(v5);
  }
  else
  {
    -[DLWHTTP3Session flushEgress](self, "flushEgress");
  }
}