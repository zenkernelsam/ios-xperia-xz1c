// -[DLWXHTTP3Socket notifyDidAdjustWindow] @ 0x1001c8aac
void __cdecl -[DLWXHTTP3Socket notifyDidAdjustWindow](DLWXHTTP3Socket *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x19

  -[DLWXHTTP3Socket updateFlushTimer](self, "updateFlushTimer");
  self->flags &= ~0x20u;
  -[DLWXHTTP3Socket updateAdjustTimer](self, "updateAdjustTimer");
  if ( self->currentWrite )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeWriteSource](v3, "resumeWriteSource");
    objc_release(v3);
  }
  else
  {
    -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
  }
}
