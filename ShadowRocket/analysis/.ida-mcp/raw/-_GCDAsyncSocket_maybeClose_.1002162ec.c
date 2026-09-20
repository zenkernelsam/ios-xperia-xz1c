// -[GCDAsyncSocket maybeClose] @ 0x1002162ec
void __cdecl -[GCDAsyncSocket maybeClose](GCDAsyncSocket *self, SEL a2)
{
  unsigned int flags; // w8

  flags = self->flags;
  if ( (flags & 0x20) != 0 )
  {
    if ( -[NSMutableArray count](self->readQueue, "count") || self->currentRead )
      return;
    if ( (self->flags & 0x40) == 0 )
    {
LABEL_10:
      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", 0);
      return;
    }
  }
  else if ( (flags & 0x40) == 0 )
  {
    return;
  }
  if ( !-[NSMutableArray count](self->writeQueue, "count") && !self->currentWrite )
    goto LABEL_10;
}
