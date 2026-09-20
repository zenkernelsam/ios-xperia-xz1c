// -[DLWLwipSocket startGracefulCloseWithError:] @ 0x100011604
void __cdecl -[DLWLwipSocket startGracefulCloseWithError:](DLWLwipSocket *self, SEL a2, id a3)
{
  id v5; // x20
  unsigned int flags; // w8

  v5 = objc_retain(a3);
  objc_storeStrong((id *)&self->pendingCloseError, a3);
  flags = self->flags;
  if ( (flags & 0x20) == 0 )
  {
    objc_storeStrong(&self->gracefulCloseRetainer, self);
    flags = self->flags;
  }
  self->flags = flags | 0x404;
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
  -[DLWLwipSocket endReadTimeout](self, "endReadTimeout");
  -[DLWLwipSocket endWriteTimeout](self, "endWriteTimeout");
  -[DLWLwipSocket clearIncomingPbufQueue](self, "clearIncomingPbufQueue");
  -[NSMutableData setLength:](self->tlsPlainBuffer, "setLength:", 0);
  -[DLWLwipSocket tryGracefulClose](self, "tryGracefulClose");
  objc_release(v5);
}
