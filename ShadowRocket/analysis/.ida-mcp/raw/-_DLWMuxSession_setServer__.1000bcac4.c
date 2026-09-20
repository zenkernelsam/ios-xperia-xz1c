// -[DLWMuxSession setServer:] @ 0x1000bcac4 size=0xc
void __cdecl -[DLWMuxSession setServer:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_server, a3);
}