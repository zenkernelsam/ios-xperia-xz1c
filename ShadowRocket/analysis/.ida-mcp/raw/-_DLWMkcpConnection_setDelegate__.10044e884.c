// -[DLWMkcpConnection setDelegate:] @ 0x10044e884
void __cdecl -[DLWMkcpConnection setDelegate:](DLWMkcpConnection *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
