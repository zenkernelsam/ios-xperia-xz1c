// -[DLWNetworkMessage isCellular] @ 0x1001b0e08
bool __cdecl -[DLWNetworkMessage isCellular](DLWNetworkMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = -[DLWInterfaceManager isCellular](v2, "isCellular");
  objc_release(v2);
  return v3;
}
