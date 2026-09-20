// -[DLWNetworkUsageMonitor reset] @ 0x1000cdb98
void __cdecl -[DLWNetworkUsageMonitor reset](DLWNetworkUsageMonitor *self, SEL a2)
{
  self->_lastTime = 0.0;
  *(_OWORD *)&self->_lastOutBytes = 0u;
  *(_OWORD *)&self->_outPerBytes = 0u;
}
