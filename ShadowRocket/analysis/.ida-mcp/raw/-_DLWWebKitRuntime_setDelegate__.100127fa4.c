// -[DLWWebKitRuntime setDelegate:] @ 0x100127fa4
void __cdecl -[DLWWebKitRuntime setDelegate:](DLWWebKitRuntime *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
