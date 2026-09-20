// -[DLWHTTP2StreamContext setPendingMessage:] @ 0x1000f09f8
void __cdecl -[DLWHTTP2StreamContext setPendingMessage:](DLWHTTP2StreamContext *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingMessage, a3);
}
