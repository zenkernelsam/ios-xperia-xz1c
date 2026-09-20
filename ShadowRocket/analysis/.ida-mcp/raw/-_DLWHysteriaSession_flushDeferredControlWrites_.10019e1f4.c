// -[DLWHysteriaSession flushDeferredControlWrites] @ 0x10019e1f4 size=0x11c
void __cdecl -[DLWHysteriaSession flushDeferredControlWrites](DLWHysteriaSession *self, SEL a2)
{
  unsigned int flags; // w8
  void *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( self->conn && !self->pendingDatagram )
  {
    flags = self->flags;
    if ( (flags & 0x400000) != 0 )
    {
      self->flags = flags & 0xFFBFFFFF;
      -[DLWHysteriaSession sendHyteria2AuthRequest](self, "sendHyteria2AuthRequest");
      if ( !self->conn || self->pendingDatagram )
        return;
      flags = self->flags;
      if ( (flags & 0x800000) == 0 )
      {
LABEL_6:
        if ( -[NSMutableIndexSet count](self->deferredCloseStreamIds, "count") )
        {
          v4 = -[NSMutableIndexSet copy](self->deferredCloseStreamIds, "copy");
          v5[0] = _NSConcreteStackBlock;
          v5[1] = 3254779904LL;
          v5[2] = sub_10019E310;
          v5[3] = &unk_1007187D0;
          v5[4] = self;
          objc_msgSend(v4, "enumerateIndexesUsingBlock:", v5);
          objc_release(v4);
        }
        return;
      }
    }
    else if ( (flags & 0x800000) == 0 )
    {
      goto LABEL_6;
    }
    self->flags = flags & 0xFF7FFFFF;
    -[DLWHysteriaSession sendHyteriaClientHello](self, "sendHyteriaClientHello");
    if ( !self->conn || self->pendingDatagram )
      return;
    goto LABEL_6;
  }
}