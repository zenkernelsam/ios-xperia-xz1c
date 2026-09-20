// -[DLWLwipSocket maybeCloseAfterWrites] @ 0x100011de0
void __cdecl -[DLWLwipSocket maybeCloseAfterWrites](DLWLwipSocket *self, SEL a2)
{
  if ( (self->flags & 8) != 0 && !-[NSMutableArray count](self->writeQueue, "count") )
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", 0);
}
