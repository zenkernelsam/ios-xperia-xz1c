// -[DLWHTTP3Session notifyDidAdjustWindow] @ 0x100058458 size=0x78
void __cdecl -[DLWHTTP3Session notifyDidAdjustWindow](DLWHTTP3Session *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x19

  -[DLWHTTP3Session updateFlushTimer](self, "updateFlushTimer");
  self->flags &= ~0x20u;
  -[DLWHTTP3Session updateAdjustTimer](self, "updateAdjustTimer");
  if ( self->currentWrite )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeWriteSource](v3, "resumeWriteSource");
    objc_release(v3);
  }
  else
  {
    -[DLWHTTP3Session flushEgress](self, "flushEgress");
  }
}