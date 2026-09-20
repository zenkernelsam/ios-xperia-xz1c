// -[DLWAnyTLSSession setRemote:] @ 0x10004b6c4 size=0x14
void __cdecl -[DLWAnyTLSSession setRemote:](DLWAnyTLSSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_remote, a3);
}