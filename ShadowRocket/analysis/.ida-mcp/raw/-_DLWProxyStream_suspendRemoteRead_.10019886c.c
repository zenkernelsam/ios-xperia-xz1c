// -[DLWProxyStream suspendRemoteRead] @ 0x10019886c
void __cdecl -[DLWProxyStream suspendRemoteRead](DLWProxyStream *self, SEL a2)
{
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x8000000);
}
