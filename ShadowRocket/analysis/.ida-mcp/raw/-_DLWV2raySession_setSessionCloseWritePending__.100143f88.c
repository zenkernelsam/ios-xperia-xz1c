// -[DLWV2raySession setSessionCloseWritePending:] @ 0x100143f88 size=0x10
void __cdecl -[DLWV2raySession setSessionCloseWritePending:](DLWV2raySession *self, SEL a2, bool a3)
{
  self->_sessionCloseWritePending = a3;
}