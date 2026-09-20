// -[DLWTailscaleTCPConnection setDelegate:] @ 0x10013c358
void __cdecl -[DLWTailscaleTCPConnection setDelegate:](DLWTailscaleTCPConnection *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
