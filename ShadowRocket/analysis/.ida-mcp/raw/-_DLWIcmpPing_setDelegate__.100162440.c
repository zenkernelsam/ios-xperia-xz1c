// -[DLWIcmpPing setDelegate:] @ 0x100162440
void __cdecl -[DLWIcmpPing setDelegate:](DLWIcmpPing *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
