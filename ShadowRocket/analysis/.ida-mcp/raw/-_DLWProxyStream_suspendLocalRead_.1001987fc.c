// -[DLWProxyStream suspendLocalRead] @ 0x1001987fc
void __cdecl -[DLWProxyStream suspendLocalRead](DLWProxyStream *self, SEL a2)
{
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x2000000);
}
