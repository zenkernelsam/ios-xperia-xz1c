// -[DLWInterfaceManager interfaceIndex] @ 0x100038104
unsigned int __cdecl -[DLWInterfaceManager interfaceIndex](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath interfaceIndex](v2, "interfaceIndex");
  objc_release(v2);
  return v3;
}
