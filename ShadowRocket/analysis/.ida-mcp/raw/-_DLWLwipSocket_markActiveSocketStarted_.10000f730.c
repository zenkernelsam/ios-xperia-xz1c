// -[DLWLwipSocket markActiveSocketStarted] @ 0x10000f730
void __cdecl -[DLWLwipSocket markActiveSocketStarted](DLWLwipSocket *self, SEL a2)
{
  if ( !self->activeSocketCounted )
  {
    self->activeSocketCounted = 1;
    -[DLWLwipContext lwipSocketDidStart](self->context, "lwipSocketDidStart");
  }
}
