// -[DLWProxyStream setDelegate:] @ 0x10019b3a8
void __cdecl -[DLWProxyStream setDelegate:](DLWProxyStream *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
