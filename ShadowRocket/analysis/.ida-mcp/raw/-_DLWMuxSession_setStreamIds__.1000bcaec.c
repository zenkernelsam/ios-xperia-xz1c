// -[DLWMuxSession setStreamIds:] @ 0x1000bcaec size=0xc
void __cdecl -[DLWMuxSession setStreamIds:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_streamIds, a3);
}