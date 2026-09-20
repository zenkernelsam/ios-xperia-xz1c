// -[DLWQuicSocket doWriteTimeout] @ 0x1000451e8
void __cdecl -[DLWQuicSocket doWriteTimeout](DLWQuicSocket *self, SEL a2)
{
  self->flags |= 0x10u;
  -[DLWQuicSocket doWriteTimeoutWithExtension:](self, "doWriteTimeoutWithExtension:", 0.0);
}
