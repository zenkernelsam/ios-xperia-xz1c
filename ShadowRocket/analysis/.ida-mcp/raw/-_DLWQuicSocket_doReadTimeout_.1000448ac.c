// -[DLWQuicSocket doReadTimeout] @ 0x1000448ac
void __cdecl -[DLWQuicSocket doReadTimeout](DLWQuicSocket *self, SEL a2)
{
  self->flags |= 8u;
  -[DLWQuicSocket doReadTimeoutWithExtension:](self, "doReadTimeoutWithExtension:", 0.0);
}
