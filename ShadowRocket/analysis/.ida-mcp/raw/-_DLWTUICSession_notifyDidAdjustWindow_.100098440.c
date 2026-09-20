// -[DLWTUICSession notifyDidAdjustWindow] @ 0x100098440 size=0x70
void __cdecl -[DLWTUICSession notifyDidAdjustWindow](DLWTUICSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x19

  self->flags &= ~0x200u;
  -[DLWTUICSession updateAdjustTimer](self, "updateAdjustTimer");
  if ( self->currentWrite )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeWriteSource](v3, "resumeWriteSource");
    objc_release(v3);
  }
  else
  {
    -[DLWTUICSession flushEgress](self, "flushEgress");
  }
}