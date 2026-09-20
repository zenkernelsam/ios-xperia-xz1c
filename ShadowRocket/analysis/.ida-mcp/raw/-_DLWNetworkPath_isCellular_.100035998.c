// -[DLWNetworkPath isCellular] @ 0x100035998
bool __cdecl -[DLWNetworkPath isCellular](DLWNetworkPath *self, SEL a2)
{
  return -[DLWNetworkPath type](self, "type") == 2;
}
