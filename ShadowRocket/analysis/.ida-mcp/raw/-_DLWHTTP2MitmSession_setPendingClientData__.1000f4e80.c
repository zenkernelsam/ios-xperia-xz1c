// -[DLWHTTP2MitmSession setPendingClientData:] @ 0x1000f4e80 size=0xc
void __cdecl -[DLWHTTP2MitmSession setPendingClientData:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingClientData, a3);
}