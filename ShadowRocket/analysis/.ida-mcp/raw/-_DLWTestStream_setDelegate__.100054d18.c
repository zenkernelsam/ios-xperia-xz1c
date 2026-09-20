// -[DLWTestStream setDelegate:] @ 0x100054d18
void __cdecl -[DLWTestStream setDelegate:](DLWTestStream *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
