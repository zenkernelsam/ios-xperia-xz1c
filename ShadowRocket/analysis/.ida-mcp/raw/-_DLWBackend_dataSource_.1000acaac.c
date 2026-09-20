// -[DLWBackend dataSource] @ 0x1000acaac size=0x18
id __cdecl -[DLWBackend dataSource](DLWBackend *self, SEL a2)
{
  void *chain; // x0

  chain = self->_chain;
  if ( !chain )
    chain = self->_delegate;
  return objc_retainAutoreleaseReturnValue(chain);
}