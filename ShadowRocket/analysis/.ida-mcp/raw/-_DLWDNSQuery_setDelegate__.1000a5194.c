// -[DLWDNSQuery setDelegate:] @ 0x1000a5194
void __cdecl -[DLWDNSQuery setDelegate:](DLWDNSQuery *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
