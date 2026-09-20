// -[DLWInterfaceManager isCellular] @ 0x100038140
bool __cdecl -[DLWInterfaceManager isCellular](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath isCellular](v2, "isCellular");
  objc_release(v2);
  return v3;
}
