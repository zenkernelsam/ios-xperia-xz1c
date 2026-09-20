// -[DLWLwipSocket preConnect:] @ 0x1000102c8
bool __cdecl -[DLWLwipSocket preConnect:](DLWLwipSocket *self, SEL a2, id *a3)
{
  const __CFString *v5; // x3
  id v6; // x20
  id v7; // x0

  if ( !self->delegateQueue )
  {
    if ( a3 )
    {
      v5 = CFSTR("delegate queue is required");
      goto LABEL_10;
    }
    return 0;
  }
  if ( (self->flags & 1) != 0 )
  {
    if ( a3 )
    {
      v5 = CFSTR("socket already started");
      goto LABEL_10;
    }
    return 0;
  }
  if ( (~self->config & 3) == 0 )
  {
    if ( a3 )
    {
      v5 = CFSTR("both IPv4 and IPv6 are disabled");
LABEL_10:
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket errorWithCode:message:](self, "errorWithCode:message:", 1, v5));
      v7 = objc_autorelease(v6);
      *a3 = v6;
      return 0;
    }
    return 0;
  }
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[DLWLwipSocket clearIncomingPbufQueue](self, "clearIncomingPbufQueue");
  self->flags &= 0xFFFFF3E3;
  return 1;
}
