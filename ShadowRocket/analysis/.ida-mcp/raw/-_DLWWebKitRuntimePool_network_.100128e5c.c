// -[DLWWebKitRuntimePool network] @ 0x100128e5c
DLWNetworkMessage *__cdecl -[DLWWebKitRuntimePool network](DLWWebKitRuntimePool *self, SEL a2)
{
  DLWNetworkMessage *network; // x0
  DLWNetworkMessage *v4; // x0
  DLWNetworkMessage *v5; // x8

  network = self->_network;
  if ( !network )
  {
    v4 = (DLWNetworkMessage *)objc_opt_new(&OBJC_CLASS___DLWNetworkMessage, a2);
    v5 = self->_network;
    self->_network = v4;
    objc_release(v5);
    network = self->_network;
  }
  return objc_retainAutoreleaseReturnValue(network);
}
