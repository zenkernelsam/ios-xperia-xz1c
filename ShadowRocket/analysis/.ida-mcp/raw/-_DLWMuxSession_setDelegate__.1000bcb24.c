// -[DLWMuxSession setDelegate:] @ 0x1000bcb24 size=0xc
void __cdecl -[DLWMuxSession setDelegate:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}