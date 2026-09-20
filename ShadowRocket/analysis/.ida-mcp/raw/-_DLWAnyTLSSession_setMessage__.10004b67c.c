// -[DLWAnyTLSSession setMessage:] @ 0x10004b67c size=0x14
void __cdecl -[DLWAnyTLSSession setMessage:](DLWAnyTLSSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_message, a3);
}