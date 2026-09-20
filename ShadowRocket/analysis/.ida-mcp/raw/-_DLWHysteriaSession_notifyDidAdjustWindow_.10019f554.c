// -[DLWHysteriaSession notifyDidAdjustWindow] @ 0x10019f554 size=0x78
void __cdecl -[DLWHysteriaSession notifyDidAdjustWindow](DLWHysteriaSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x19

  -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
  self->flags &= ~0x20000u;
  -[DLWHysteriaSession updateAdjustTimer](self, "updateAdjustTimer");
  if ( self->currentWrite )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeWriteSource](v3, "resumeWriteSource");
    objc_release(v3);
  }
  else
  {
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
  }
}