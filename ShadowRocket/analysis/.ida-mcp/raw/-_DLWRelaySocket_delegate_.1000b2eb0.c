// -[DLWRelaySocket delegate] @ 0x1000b2eb0
DLWRelaySocketDelegate *__cdecl -[DLWRelaySocket delegate](DLWRelaySocket *self, SEL a2)
{
  return (DLWRelaySocketDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
