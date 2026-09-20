// -[DLWNetworkMessage wifi] @ 0x1001b0c98
DLWNetworkWifiMessage *__cdecl -[DLWNetworkMessage wifi](DLWNetworkMessage *self, SEL a2)
{
  DLWNetworkWifiMessage *wifi; // x0
  DLWNetworkWifiMessage *v4; // x0
  DLWNetworkWifiMessage *v5; // x8

  wifi = self->_wifi;
  if ( !wifi )
  {
    v4 = (DLWNetworkWifiMessage *)objc_opt_new(&OBJC_CLASS___DLWNetworkWifiMessage, a2);
    v5 = self->_wifi;
    self->_wifi = v4;
    objc_release(v5);
    wifi = self->_wifi;
  }
  return objc_retainAutoreleaseReturnValue(wifi);
}
