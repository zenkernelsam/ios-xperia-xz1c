// -[DLWDNSBaseSocket setDelegate:] @ 0x1001c0128 size=0xc
void __cdecl -[DLWDNSBaseSocket setDelegate:](DLWDNSBaseSocket *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}