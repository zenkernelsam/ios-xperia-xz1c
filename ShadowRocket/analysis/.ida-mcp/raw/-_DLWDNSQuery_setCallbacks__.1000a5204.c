// -[DLWDNSQuery setCallbacks:] @ 0x1000a5204
void __cdecl -[DLWDNSQuery setCallbacks:](DLWDNSQuery *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_callbacks, a3);
}
