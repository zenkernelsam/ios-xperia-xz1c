// -[DLWLowSocket clearLwipTCPFlows] @ 0x100024cac size=0x8
void __cdecl -[DLWLowSocket clearLwipTCPFlows](DLWLowSocket *self, SEL a2)
{
  -[DLWLwipContext clearTCPFlows](self->_lwipContext, "clearTCPFlows");
}