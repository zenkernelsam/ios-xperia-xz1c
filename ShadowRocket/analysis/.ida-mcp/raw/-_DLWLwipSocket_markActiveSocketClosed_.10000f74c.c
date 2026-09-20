// -[DLWLwipSocket markActiveSocketClosed] @ 0x10000f74c
void __cdecl -[DLWLwipSocket markActiveSocketClosed](DLWLwipSocket *self, SEL a2)
{
  if ( self->activeSocketCounted )
  {
    self->activeSocketCounted = 0;
    -[DLWLwipContext lwipSocketDidClose](self->context, "lwipSocketDidClose");
  }
}
