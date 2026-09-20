// -[DLWMuxSessionGroup setSession:] @ 0x10000bdc4 size=0xc
void __cdecl -[DLWMuxSessionGroup setSession:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_session, a3);
}